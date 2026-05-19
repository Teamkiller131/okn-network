#include <okn/network/reconnect/reconnect.hpp>
#include <algorithm>
#include <cmath>

namespace okn::network {

ReconnectManager::ReconnectManager(ITransport& transport)
    : transport_(&transport)
{
}

void ReconnectManager::configure(const ReconnectConfig& config)
{
    config_ = config;
}

auto ReconnectManager::connect(const NetAddress& addr) -> bool
{
    address_ = addr;
    attempts_ = 0;
    state_ = State::kConnecting;

    if (transport_->is_connected()) {
        state_ = State::kConnected;
        return true;
    }

    return false;
}

void ReconnectManager::disconnect()
{
    transport_->close();
    state_ = State::kDisconnected;
    attempts_ = 0;
    delay_timer_ = 0.0f;
}

void ReconnectManager::update(f32 delta_time)
{
    switch (state_) {
    case State::kDisconnected:
    case State::kConnected:
        break;

    case State::kConnecting:
    case State::kReconnecting:
        if (transport_->is_connected()) {
            state_ = State::kConnected;
            attempts_ = 0;
            delay_timer_ = 0.0f;
            return;
        }

        delay_timer_ += delta_time;
        const f32 current_delay = config_.initial_delay_ms * 0.001f *
            std::pow(config_.delay_multiplier, static_cast<f32>(attempts_));
        const f32 max_delay = config_.max_delay_ms * 0.001f;
        const f32 clamped_delay = std::min(current_delay, max_delay);

        if (delay_timer_ >= clamped_delay) {
            delay_timer_ = 0.0f;
            if (attempts_ < config_.max_attempts) {
                attempts_++;
                state_ = State::kReconnecting;
                connect(address_);
            } else {
                state_ = State::kDisconnected;
                attempts_ = 0;
            }
        }
        break;
    }
}

auto ReconnectManager::is_connected() const -> bool
{
    return state_ == State::kConnected;
}

} // namespace okn::network
