#pragma once

#include <okn/core/api/types.hpp>

#include <algorithm>
#include <cstring>
#include <vector>

namespace okn::network {

using okn::core::u8;
using okn::core::usize;

class RingBuffer {
public:
    explicit RingBuffer(usize capacity)
        : buffer_(capacity)
        , capacity_(capacity)
        , read_pos_(0)
        , write_pos_(0)
        , readable_(0)
    {
    }

    auto write(const void* data, usize size) -> usize
    {
        if (size == 0 || readable_ == capacity_) return 0;

        usize to_write = std::min(size, capacity_ - readable_);
        const auto* src = static_cast<const u8*>(data);

        usize first_part = std::min(to_write, capacity_ - write_pos_);
        std::memcpy(buffer_.data() + write_pos_, src, first_part);

        if (to_write > first_part) {
            std::memcpy(buffer_.data(), src + first_part, to_write - first_part);
        }

        write_pos_ = (write_pos_ + to_write) % capacity_;
        readable_ += to_write;
        return to_write;
    }

    auto read(void* out, usize size) -> usize
    {
        usize consumed = peek(out, size);
        skip(consumed);
        return consumed;
    }

    auto peek(void* out, usize size) const -> usize
    {
        if (size == 0 || readable_ == 0) return 0;

        usize to_read = std::min(size, readable_);
        auto* dst = static_cast<u8*>(out);

        usize first_part = std::min(to_read, capacity_ - read_pos_);
        std::memcpy(dst, buffer_.data() + read_pos_, first_part);

        if (to_read > first_part) {
            std::memcpy(dst + first_part, buffer_.data(), to_read - first_part);
        }

        return to_read;
    }

    void skip(usize size)
    {
        usize to_skip = std::min(size, readable_);
        read_pos_ = (read_pos_ + to_skip) % capacity_;
        readable_ -= to_skip;
    }

    auto readable() const -> usize { return readable_; }

    auto writable() const -> usize { return capacity_ - readable_; }

    void clear()
    {
        read_pos_ = 0;
        write_pos_ = 0;
        readable_ = 0;
    }

    auto data() -> u8* { return buffer_.data(); }

private:
    std::vector<u8> buffer_;
    usize capacity_;
    usize read_pos_ = 0;
    usize write_pos_ = 0;
    usize readable_ = 0;
};

} // namespace okn::network
