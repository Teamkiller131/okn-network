#pragma once

#include <okn/core/api/types.hpp>

#include <algorithm>
#include <cstring>
#include <vector>

namespace okn::network {

using okn::core::u8;
using okn::core::usize;

class ChainBuffer {
public:
    struct Segment {
        const u8* data;
        usize size;
    };

    auto push_back(const void* data, usize size) -> void
    {
        if (size == 0) return;

        auto& buf = storage_.emplace_back(size);
        std::memcpy(buf.data(), data, size);

        segments_.push_back({buf.data(), size});
        total_size_ += size;
    }

    auto extract(void* out, usize max_size) -> usize
    {
        if (total_size_ == 0 || max_size == 0) return 0;

        usize extracted = 0;
        auto* dst = static_cast<u8*>(out);
        usize seg_idx = 0;

        while (seg_idx < segments_.size() && extracted < max_size) {
            usize to_copy = std::min(segments_[seg_idx].size, max_size - extracted);
            std::memcpy(dst + extracted, segments_[seg_idx].data, to_copy);
            extracted += to_copy;
            ++seg_idx;
        }

        clear();
        return extracted;
    }

    void clear()
    {
        segments_.clear();
        storage_.clear();
        total_size_ = 0;
    }

    auto total_size() const -> usize { return total_size_; }

    auto segments() const -> const std::vector<Segment>& { return segments_; }

private:
    std::vector<Segment> segments_;
    std::vector<std::vector<u8>> storage_;
    usize total_size_ = 0;
};

} // namespace okn::network
