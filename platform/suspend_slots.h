#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace mino {

// One slot per core ID. Callers may publish a restored core only after Restored.
class SuspendSlots {
  public:
    using State = std::vector<uint8_t>;
    enum class RestoreResult { Missing, Rejected, StorageError, Restored };

    explicit SuspendSlots(const std::string &saveRoot);
    bool exists(const std::string &id) const;
    bool save(const std::string &id, const State &state) const;
    bool discard(const std::string &id) const;
    RestoreResult restore(const std::string &id,
                          const std::function<bool(const State &)> &load) const;

  private:
    std::filesystem::path root_;
    std::filesystem::path path(const std::string &id) const;
};

} // namespace mino
