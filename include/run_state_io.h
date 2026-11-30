#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

namespace mino {

class RunStateWriter {
  public:
    explicit RunStateWriter(std::vector<uint8_t> &state) : state_(state) { state_.clear(); }

    template <typename... T> void operator()(const T &...value) { (write(value), ...); }
    void text(const std::string &value) {
        write(uint32_t(value.size()));
        state_.insert(state_.end(), value.begin(), value.end());
    }
    template <class Container, class Transfer>
    void sequence(const Container &values, Transfer transfer, uint32_t) {
        write(uint32_t(values.size()));
        for (const auto &value : values)
            transfer(*this, value);
    }
    template <class Optional, class Transfer> void optional(const Optional &value, Transfer transfer) {
        write(bool(value));
        if (value)
            transfer(*this, *value);
    }

  private:
    template <typename T, std::size_t N> void write(const std::array<T, N> &values) {
        for (const auto &value : values)
            write(value);
    }
    template <typename T> void write(T value) {
        static_assert(std::is_arithmetic_v<T> && sizeof(T) <= sizeof(uint64_t));
        if constexpr (std::is_same_v<T, bool>) {
            state_.push_back(value ? 1 : 0);
        } else {
            using Bits = std::conditional_t<sizeof(T) == 1, uint8_t,
                                           std::conditional_t<sizeof(T) == 8, uint64_t, uint32_t>>;
            static_assert(sizeof(T) == sizeof(Bits));
            Bits bits;
            std::memcpy(&bits, &value, sizeof(bits));
            for (std::size_t i = 0; i < sizeof(bits); ++i)
                state_.push_back(uint8_t(bits >> (i * 8)));
        }
    }

    std::vector<uint8_t> &state_;
};

class RunStateReader {
  public:
    explicit RunStateReader(const std::vector<uint8_t> &state) : state_(state) {}

    template <typename... T> void operator()(T &...value) { (read(value), ...); }
    bool valid() const { return valid_; }
    bool complete() const { return valid_ && position_ == state_.size(); }
    void reject() { valid_ = false; }
    template <class Container, class Transfer>
    void sequence(Container &values, Transfer transfer, uint32_t limit) {
        uint32_t size = 0;
        read(size);
        if (!valid_ || size > limit) {
            reject();
            return;
        }
        values.resize(size);
        for (auto &value : values) {
            transfer(*this, value);
            if (!valid_)
                return;
        }
    }
    template <class Optional, class Transfer> void optional(Optional &value, Transfer transfer) {
        bool present = false;
        read(present);
        if (valid_ && present) {
            if (!value)
                value.emplace();
            transfer(*this, *value);
        } else {
            value.reset();
        }
    }
    void text(std::string &value, uint32_t limit = 1024) {
        uint32_t size = 0;
        read(size);
        if (!valid_ || size > limit || size > state_.size() - position_) {
            valid_ = false;
            return;
        }
        value.assign(reinterpret_cast<const char *>(state_.data() + position_), size);
        position_ += size;
    }

  private:
    template <typename T, std::size_t N> void read(std::array<T, N> &values) {
        for (auto &value : values)
            read(value);
    }
    template <typename T> void read(T &value) {
        static_assert(std::is_arithmetic_v<T> && sizeof(T) <= sizeof(uint64_t));
        constexpr std::size_t width = std::is_same_v<T, bool> ? 1 : sizeof(T);
        if (!valid_ || width > state_.size() - position_) {
            valid_ = false;
            return;
        }
        if constexpr (std::is_same_v<T, bool>) {
            const auto byte = state_[position_++];
            valid_ = byte < 2;
            value = byte != 0;
        } else {
            using Bits = std::conditional_t<sizeof(T) == 1, uint8_t,
                                           std::conditional_t<sizeof(T) == 8, uint64_t, uint32_t>>;
            static_assert(sizeof(T) == sizeof(Bits));
            Bits bits = 0;
            for (std::size_t i = 0; i < sizeof(bits); ++i)
                bits |= Bits(state_[position_++]) << (i * 8);
            std::memcpy(&value, &bits, sizeof(value));
            if constexpr (std::is_floating_point_v<T>)
                valid_ = std::isfinite(value);
        }
    }

    const std::vector<uint8_t> &state_;
    std::size_t position_ = 0;
    bool valid_ = true;
};

} // namespace mino
