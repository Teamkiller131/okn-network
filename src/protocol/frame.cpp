#include <okn/network/protocol/frame.hpp>

#include <algorithm>
#include <cstring>

namespace okn::network {

auto FrameCodec::encode(const FrameHeader& header, const void* payload, usize payload_size)
    -> std::vector<u8>
{
    std::vector<u8> buffer(sizeof(FrameHeader) + payload_size);
    std::memcpy(buffer.data(), &header, sizeof(FrameHeader));

    if (payload_size > 0 && payload != nullptr) {
        std::memcpy(buffer.data() + sizeof(FrameHeader), payload, payload_size);
    }

    return buffer;
}

auto FrameCodec::decode(const void* data, usize size)
    -> std::optional<std::pair<FrameHeader, std::vector<u8>>>
{
    if (size < sizeof(FrameHeader)) return std::nullopt;

    FrameHeader header{};
    std::memcpy(&header, data, sizeof(FrameHeader));

    static constexpr u32 kMagic = 0x4F4B4E4E;
    if (header.magic != kMagic) return std::nullopt;

    std::vector<u8> payload;
    usize remaining = size - sizeof(FrameHeader);
    usize actual_payload = std::min(static_cast<usize>(header.payload_size), remaining);

    if (actual_payload > 0) {
        payload.resize(actual_payload);
        std::memcpy(payload.data(), static_cast<const u8*>(data) + sizeof(FrameHeader), actual_payload);
    }

    return std::make_pair(header, std::move(payload));
}

} // namespace okn::network
