#pragma once

#include <okn/network/network_types.hpp>
#include <vector>
#include <random>

namespace okn::network {

class FaultInjector {
public:
    struct Config {
        f32 packet_loss_rate = 0.0f;
        f32 latency_ms_min = 0.0f;
        f32 latency_ms_max = 0.0f;
        f32 jitter_ms = 0.0f;
        f32 duplicate_rate = 0.0f;
        bool enabled = false;
    };

    // seed != 0 → a reproducible fault stream (what a record/replay harness needs);
    // seed == 0 (default) → clock-seeded, different every run.
    explicit FaultInjector(u32 seed = 0);
    ~FaultInjector();

    FaultInjector(const FaultInjector&) = delete;
    FaultInjector& operator=(const FaultInjector&) = delete;

    void configure(const Config& cfg);
    auto config() const -> const Config&;

    auto should_drop() -> bool;
    auto should_duplicate() -> bool;
    auto latency_ms() -> f32;

    auto process_outgoing(const void* data, usize size,
                          std::vector<u8>& out_buffer) -> bool;
    auto total_dropped() const -> u64;
    auto total_duplicated() const -> u64;
    void reset_stats();

private:
    Config config_;
    u64 dropped_count_ = 0;
    u64 duplicated_count_ = 0;
    std::mt19937 rng_;
};

} // namespace okn::network
