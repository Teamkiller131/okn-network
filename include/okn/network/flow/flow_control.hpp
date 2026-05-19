#pragma once

#include <okn/network/network_types.hpp>
#include <chrono>

namespace okn::network {

class TokenBucket {
public:
    struct Config {
        f32 rate_bytes_per_sec = 1024.0f * 1024.0f;
        f32 burst_bytes = 256.0f * 1024.0f;
    };

    TokenBucket();
    explicit TokenBucket(const Config& cfg);

    void configure(const Config& cfg);
    auto config() const -> const Config&;

    auto consume(usize bytes) -> bool;
    auto available() const -> usize;
    auto tokens() const -> f32;
    void refill();
    void reset();

private:
    Config config_;
    f32 tokens_ = 0.0f;
    std::chrono::steady_clock::time_point last_refill_;
};

} // namespace okn::network
