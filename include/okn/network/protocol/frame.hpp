#pragma once

#include <okn/core/api/types.hpp>
#include <okn/network/network_types.hpp>

#include <cstring>
#include <optional>
#include <utility>
#include <vector>

namespace okn::network {

class FrameCodec {
public:
    auto encode(const FrameHeader& header, const void* payload, usize payload_size) -> std::vector<u8>;

    auto decode(const void* data, usize size)
        -> std::optional<std::pair<FrameHeader, std::vector<u8>>>;

    static auto header_size() -> usize { return sizeof(FrameHeader); }
};

} // namespace okn::network
