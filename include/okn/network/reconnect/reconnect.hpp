#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>

namespace okn::network {

class ReconnectManager {
public:
    enum class State {
        kDisconnected,
        kConnecting,
        kConnected,
        kReconnecting,
    };

    explicit ReconnectManager(ITransport& transport);

    auto connect(const NetAddress& addr) -> bool;
    void disconnect();
    void update(f32 delta_time);

    auto is_connected() const -> bool;
    auto state() const -> State { return state_; }

    void configure(const ReconnectConfig& config);

private:
    ITransport* transport_;
    NetAddress address_;
    State state_ = State::kDisconnected;
    ReconnectConfig config_;
    u32 attempts_ = 0;
    f32 delay_timer_ = 0.0f;
};

} // namespace okn::network
