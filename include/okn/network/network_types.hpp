#pragma once

#include <okn/core/api/types.hpp>
#include <vector>
#include <functional>

namespace okn::network {

using okn::core::i64;
using okn::core::u8;
using okn::core::u16;
using okn::core::u32;
using okn::core::u64;
using okn::core::usize;
using okn::core::f32;
using okn::core::f64;

using Port = u16;

// ── 传输接口 ──

class ITransport {
public:
    virtual ~ITransport() = default;
    virtual auto send(const void* data, usize size) -> usize = 0;
    virtual auto recv(void* buffer, usize size) -> usize = 0;
    virtual auto is_connected() const -> bool = 0;
    virtual void close() = 0;
    virtual void disconnect() {}
};

// ── 缓冲区链 ──

struct NetBuffer {
    u8* data = nullptr;
    usize size = 0;
    usize capacity = 0;
    usize read_pos = 0;
    usize write_pos = 0;
};

struct FrameHeader {
    u32 magic = 0x4F4B4E4E;
    u16 version = 1;
    u16 flags = 0;
    u32 sequence = 0;
    u32 ack = 0;
    u32 ack_bitfield = 0;
    u64 timestamp = 0;
    u32 payload_size = 0;
};

struct NetAddress {
    u32 ip = 0;
    Port port = 0;
};

struct ReconnectConfig {
    u32 max_attempts = 5;
    f32 initial_delay_ms = 500.0f;
    f32 max_delay_ms = 10000.0f;
    f32 delay_multiplier = 2.0f;
};

} // namespace okn::network
