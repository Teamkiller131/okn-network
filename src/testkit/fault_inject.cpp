#include <okn/network/testkit/fault_inject.hpp>
#include <chrono>
#include <cstring>

namespace okn::network {

FaultInjector::FaultInjector(u32 seed)
    : rng_(seed != 0 ? seed
                     : static_cast<u32>(
                           std::chrono::steady_clock::now().time_since_epoch().count()))
{
}

FaultInjector::~FaultInjector() = default;

void FaultInjector::configure(const Config& cfg)
{
    config_ = cfg;
}

auto FaultInjector::config() const -> const Config&
{
    return config_;
}

auto FaultInjector::should_drop() -> bool
{
    if (!config_.enabled || config_.packet_loss_rate <= 0.0f) return false;

    std::uniform_real_distribution<f32> dist(0.0f, 1.0f);
    bool drop = dist(rng_) < config_.packet_loss_rate;
    if (drop) {
        ++dropped_count_;
    }
    return drop;
}

auto FaultInjector::should_duplicate() -> bool
{
    if (!config_.enabled || config_.duplicate_rate <= 0.0f) return false;

    std::uniform_real_distribution<f32> dist(0.0f, 1.0f);
    bool dup = dist(rng_) < config_.duplicate_rate;
    if (dup) {
        ++duplicated_count_;
    }
    return dup;
}

auto FaultInjector::latency_ms() -> f32
{
    if (!config_.enabled) return 0.0f;
    if (config_.latency_ms_max <= 0.0f) return 0.0f;

    f32 base = config_.latency_ms_min;
    if (config_.latency_ms_max > config_.latency_ms_min) {
        std::uniform_real_distribution<f32> dist(config_.latency_ms_min, config_.latency_ms_max);
        base = dist(rng_);
    }

    if (config_.jitter_ms > 0.0f) {
        std::uniform_real_distribution<f32> jitter_dist(-config_.jitter_ms, config_.jitter_ms);
        base += jitter_dist(rng_);
    }

    return std::max(0.0f, base);
}

auto FaultInjector::process_outgoing(const void* data, usize size,
                                     std::vector<u8>& out_buffer) -> bool
{
    out_buffer.clear();
    if (!config_.enabled) {
        const auto* src = static_cast<const u8*>(data);
        out_buffer.assign(src, src + size);
        return true;
    }

    if (should_drop()) {
        return false;
    }

    const auto* src = static_cast<const u8*>(data);
    out_buffer.assign(src, src + size);
    return true;
}

auto FaultInjector::total_dropped() const -> u64
{
    return dropped_count_;
}

auto FaultInjector::total_duplicated() const -> u64
{
    return duplicated_count_;
}

void FaultInjector::reset_stats()
{
    dropped_count_ = 0;
    duplicated_count_ = 0;
}

} // namespace okn::network
