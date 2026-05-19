#pragma once

#include <okn/core/api/types.hpp>

#include <cstring>
#include <vector>

namespace okn::network {

using okn::core::u8;
using okn::core::u16;
using okn::core::u32;
using okn::core::u64;
using okn::core::usize;

enum class MessageType : u16 {
    kConnect = 1,
    kDisconnect = 2,
    kPing = 3,
    kPong = 4,
    kData = 5,
    kAck = 6
};

struct Message {
    MessageType type = MessageType::kData;
    u32 sequence = 0;
    u64 timestamp = 0;
    std::vector<u8> payload;
};

class MessageSerializer {
public:
    static auto serialize(const Message& msg) -> std::vector<u8>
    {
        // [type:u16][sequence:u32][timestamp:u64][payload_size:u32][payload:bytes]
        static constexpr usize kHeaderSize = sizeof(u16) + sizeof(u32) + sizeof(u64) + sizeof(u32);

        std::vector<u8> buffer(kHeaderSize + msg.payload.size());

        usize offset = 0;
        u16 type_val = static_cast<u16>(msg.type);
        std::memcpy(buffer.data() + offset, &type_val, sizeof(u16));
        offset += sizeof(u16);

        std::memcpy(buffer.data() + offset, &msg.sequence, sizeof(u32));
        offset += sizeof(u32);

        std::memcpy(buffer.data() + offset, &msg.timestamp, sizeof(u64));
        offset += sizeof(u64);

        u32 payload_size = static_cast<u32>(msg.payload.size());
        std::memcpy(buffer.data() + offset, &payload_size, sizeof(u32));
        offset += sizeof(u32);

        if (!msg.payload.empty()) {
            std::memcpy(buffer.data() + offset, msg.payload.data(), msg.payload.size());
        }

        return buffer;
    }

    static auto deserialize(const void* data, usize size) -> Message
    {
        static constexpr usize kHeaderSize = sizeof(u16) + sizeof(u32) + sizeof(u64) + sizeof(u32);

        Message msg;
        if (size < kHeaderSize) return msg;

        const auto* src = static_cast<const u8*>(data);
        usize offset = 0;

        u16 type_val;
        std::memcpy(&type_val, src + offset, sizeof(u16));
        msg.type = static_cast<MessageType>(type_val);
        offset += sizeof(u16);

        std::memcpy(&msg.sequence, src + offset, sizeof(u32));
        offset += sizeof(u32);

        std::memcpy(&msg.timestamp, src + offset, sizeof(u64));
        offset += sizeof(u64);

        u32 payload_size;
        std::memcpy(&payload_size, src + offset, sizeof(u32));
        offset += sizeof(u32);

        if (payload_size > 0 && offset + payload_size <= size) {
            msg.payload.resize(payload_size);
            std::memcpy(msg.payload.data(), src + offset, payload_size);
        }

        return msg;
    }
};

} // namespace okn::network
