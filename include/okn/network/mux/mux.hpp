#pragma once

#include <okn/network/network_types.hpp>
#include <vector>
#include <cstdint>

namespace okn::network {

class ITransport;

class ConnectionMux {
public:
    struct ChannelId {
        u32 value = 0;
        auto operator==(const ChannelId& other) const -> bool { return value == other.value; }
    };

    struct ChannelConfig {
        u32 max_buffer = 65536;
        bool reliable = true;
    };

    ConnectionMux();
    explicit ConnectionMux(ITransport& transport);
    ~ConnectionMux();

    ConnectionMux(const ConnectionMux&) = delete;
    ConnectionMux& operator=(const ConnectionMux&) = delete;

    auto bind(ITransport& transport) -> void;
    auto create_channel(ChannelId id, const ChannelConfig& cfg = {}) -> bool;
    auto close_channel(ChannelId id) -> void;
    auto send_channel(ChannelId id, const void* data, usize size) -> usize;
    auto recv_channel(ChannelId id, void* buffer, usize size) -> usize;
    auto channel_count() const -> usize;

    void update();

private:
    ITransport* transport_ = nullptr;

    struct Channel {
        ChannelId id;
        ChannelConfig cfg;
        std::vector<u8> recv_buffer;
        bool active = true;
    };

    std::vector<Channel> channels_;
    std::vector<u8> scratch_;
};

} // namespace okn::network
