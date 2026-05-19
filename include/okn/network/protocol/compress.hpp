#pragma once

#include <okn/network/network_types.hpp>

namespace okn::network {

class RleCompressor {
public:
    RleCompressor() = default;

    auto compress(const u8* src, usize src_size, u8* dst, usize dst_capacity) -> usize;
    auto decompress(const u8* src, usize src_size, u8* dst, usize dst_capacity) -> usize;
    auto max_compressed_size(usize src_size) const -> usize;
};

} // namespace okn::network
