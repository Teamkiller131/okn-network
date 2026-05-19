#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>

namespace okn::network {

class Heartbeat {
public:
    struct Config {
        f32 interval = 1.0f;
        f32 timeout = 5.0f;
    };

    explicit Heartbeat(ITransport& transport);

    void update(f32 delta_time);
    auto is_alive() const -> bool;

    void configure(const Config& cfg);

private:
    ITransport* transport_;
    Config config_;
    f32 time_since_send_ = 0.0f;
    f32 time_since_recv_ = 0.0f;
    bool alive_ = true;
};

} // namespace okn::network
