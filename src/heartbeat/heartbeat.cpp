#include <okn/network/heartbeat/heartbeat.hpp>

namespace okn::network {

Heartbeat::Heartbeat(ITransport& transport)
    : transport_(&transport)
{
}

void Heartbeat::configure(const Config& cfg)
{
    config_ = cfg;
}

void Heartbeat::update(f32 delta_time)
{
    time_since_send_ += delta_time;
    time_since_recv_ += delta_time;

    if (time_since_send_ >= config_.interval) {
        transport_->send(nullptr, 0);
        time_since_send_ = 0.0f;
    }

    if (time_since_recv_ >= config_.timeout) {
        alive_ = false;
    }
}

auto Heartbeat::is_alive() const -> bool
{
    return alive_;
}

} // namespace okn::network
