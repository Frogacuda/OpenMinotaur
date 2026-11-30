#include "suspend_slots.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <miniz.h>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace mino {
namespace {

constexpr std::array<char, 8> magic{'M', 'I', 'N', 'O', 'R', 'U', 'N', 1};
constexpr size_t maxStateSize = 32 * 1024 * 1024;

// A stable lock file serializes resume and replacement across app processes.
// The operating system releases the lock if its owner exits during a restore.
class SlotLock {
  public:
    explicit SlotLock(std::filesystem::path file) {
        file += ".lock";
#ifdef _WIN32
        handle_ = CreateFileW(file.c_str(), GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
        OVERLAPPED range{};
        locked_ = handle_ != INVALID_HANDLE_VALUE &&
                  LockFileEx(handle_, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &range);
#else
        fd_ = open(file.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (fd_ >= 0) {
            int result;
            do {
                result = flock(fd_, LOCK_EX);
            } while (result < 0 && errno == EINTR);
            locked_ = result == 0;
        }
#endif
    }
    ~SlotLock() {
#ifdef _WIN32
        if (locked_) {
            OVERLAPPED range{};
            UnlockFileEx(handle_, 0, 1, 0, &range);
        }
        if (handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
#else
        if (fd_ >= 0)
            close(fd_);
#endif
    }
    SlotLock(const SlotLock &) = delete;
    SlotLock &operator=(const SlotLock &) = delete;
    explicit operator bool() const { return locked_; }

  private:
    bool locked_ = false;
#ifdef _WIN32
    HANDLE handle_ = INVALID_HANDLE_VALUE;
#else
    int fd_ = -1;
#endif
};

bool replaceSlot(const std::filesystem::path &from, const std::filesystem::path &to) {
#ifdef _WIN32
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    std::error_code error;
    std::filesystem::rename(from, to, error);
    return !error;
#endif
}

uint32_t checksum(const SuspendSlots::State &state) {
    return uint32_t(mz_crc32(0, state.data(), state.size()));
}

void writeWord(std::ostream &out, uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        out.put(char(uint8_t(value >> shift)));
}

uint32_t readWord(std::istream &in) {
    uint32_t value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8)
        value |= uint32_t(uint8_t(in.get())) << shift;
    return value;
}

bool readSlot(std::istream &in, const std::string &id, SuspendSlots::State &state) {
    std::array<char, magic.size()> signature{};
    in.read(signature.data(), signature.size());
    if (signature != magic || in.get() != int(id.size()))
        return false;
    std::string storedId(id.size(), '\0');
    in.read(storedId.data(), storedId.size());
    const uint32_t size = readWord(in);
    const uint32_t expected = readWord(in);
    if (!in || storedId != id || !size || size > maxStateSize)
        return false;
    state.resize(size);
    in.read(reinterpret_cast<char *>(state.data()), size);
    return in && in.peek() == std::char_traits<char>::eof() && !in.bad() &&
           checksum(state) == expected;
}

} // namespace

SuspendSlots::SuspendSlots(const std::string &saveRoot)
    : root_(std::filesystem::u8path(saveRoot) / "suspended-runs") {}

std::filesystem::path SuspendSlots::path(const std::string &id) const {
    if (id.empty() || id.size() > 64 || !std::all_of(id.begin(), id.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        }))
        return {};
    return root_ / (id + ".run");
}

bool SuspendSlots::exists(const std::string &id) const {
    const auto file = path(id);
    std::error_code error;
    return !file.empty() && std::filesystem::is_regular_file(file, error);
}

bool SuspendSlots::save(const std::string &id, const State &state) const {
    const auto file = path(id);
    if (file.empty() || state.empty() || state.size() > maxStateSize)
        return false;
    std::error_code error;
    std::filesystem::create_directories(root_, error);
    if (error)
        return false;
    const SlotLock lock(file);
    if (!lock)
        return false;

    auto temporary = file;
    temporary += ".tmp";
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    out.write(magic.data(), magic.size());
    out.put(char(id.size()));
    out.write(id.data(), id.size());
    writeWord(out, uint32_t(state.size()));
    writeWord(out, checksum(state));
    out.write(reinterpret_cast<const char *>(state.data()), state.size());
    out.close();
    if (out && replaceSlot(temporary, file))
        return true;
    std::filesystem::remove(temporary, error);
    return false;
}

bool SuspendSlots::discard(const std::string &id) const {
    const auto file = path(id);
    if (file.empty())
        return false;
    std::error_code error;
    if (!std::filesystem::exists(root_, error))
        return !error;
    const SlotLock lock(file);
    if (!lock)
        return false;
    if (!std::filesystem::exists(file, error))
        return !error;
    return std::filesystem::is_regular_file(file, error) && std::filesystem::remove(file, error);
}

SuspendSlots::RestoreResult SuspendSlots::restore(
    const std::string &id, const std::function<bool(const State &)> &load) const {
    const auto file = path(id);
    if (file.empty())
        return RestoreResult::StorageError;
    std::error_code error;
    if (!std::filesystem::exists(root_, error))
        return error ? RestoreResult::StorageError : RestoreResult::Missing;
    const SlotLock lock(file);
    if (!lock)
        return RestoreResult::StorageError;
    if (!std::filesystem::exists(file, error))
        return error ? RestoreResult::StorageError : RestoreResult::Missing;
    std::ifstream in(file, std::ios::binary);
    if (!in)
        return RestoreResult::StorageError;
    State state;
    if (!readSlot(in, id, state))
        return RestoreResult::Rejected;
    in.close();
    if (!load(state))
        return RestoreResult::Rejected;
    if (!std::filesystem::remove(file, error))
        return RestoreResult::StorageError;
    return RestoreResult::Restored;
}

} // namespace mino
