#include <okn/network/flow/flow_control.hpp>
#include <algorithm>

namespace okn::network {

TokenBucket::TokenBucket()
    : tokens_(0.0f)
    , last_refill_(std::chrono::steady_clock::now())
{
    config_.rate_bytes_per_sec = 1024.0f * 1024.0f;
    config_.burst_bytes = config_.rate_bytes_per_sec;
    tokens_ = config_.burst_bytes;
}

TokenBucket::TokenBucket(const Config& cfg)
    : config_(cfg)
    , tokens_(cfg.burst_bytes)
    , last_refill_(std::chrono::steady_clock::now())
{
}

void TokenBucket::configure(const Config& cfg)
{
    config_ = cfg;
}

auto TokenBucket::config() const -> const Config&
{
    return config_;
}

auto TokenBucket::consume(usize bytes) -> bool
{
    refill();
    f32 needed = static_cast<f32>(bytes);
    if (tokens_ >= needed) {
        tokens_ -= needed;
        return true;
    }
    return false;
}

auto TokenBucket::available() const -> usize
{
    return static_cast<usize>(std::max(0.0f, tokens_));
}

auto TokenBucket::tokens() const -> f32
{
    return tokens_;
}

void TokenBucket::refill()
{
    auto now = std::chrono::steady_clock::now();
    f32 elapsed = std::chrono::duration<f32>(now - last_refill_).count();

    if (elapsed > 0.0f && config_.rate_bytes_per_sec > 0.0f) {
        tokens_ += elapsed * config_.rate_bytes_per_sec;
        if (tokens_ > config_.burst_bytes) {
            tokens_ = config_.burst_bytes;
        }
    }

    last_refill_ = now;
}

void TokenBucket::reset()
{
    tokens_ = config_.burst_bytes;
    last_refill_ = std::chrono::steady_clock::now();
}

} // namespace okn::network
