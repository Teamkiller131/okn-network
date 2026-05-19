#pragma once

#include <okn/network/network_types.hpp>
#include <chrono>
#include <string>

namespace okn::network {

class NetworkMetrics {
public:
    struct Snapshot {
        u64 bytes_sent = 0;
        u64 bytes_recv = 0;
        u64 packets_sent = 0;
        u64 packets_recv = 0;
        u64 packets_lost = 0;
        u64 packets_retransmitted = 0;
        f32 avg_latency_ms = 0.0f;
        f32 throughput_send_bps = 0.0f;
        f32 throughput_recv_bps = 0.0f;
        f32 loss_rate = 0.0f;
        u64 connection_count = 0;
        u64 timestamp_ms = 0;
    };

    NetworkMetrics() = default;

    void record_send(usize bytes);
    void record_recv(usize bytes);
    void record_packet_sent();
    void record_packet_recv();
    void record_packet_lost();
    void record_packet_retransmit();
    void record_latency(f32 ms);
    void set_connection_count(u64 count);

    auto snapshot() const -> Snapshot;
    void reset();

private:
    u64 bytes_sent_ = 0;
    u64 bytes_recv_ = 0;
    u64 packets_sent_ = 0;
    u64 packets_recv_ = 0;
    u64 packets_lost_ = 0;
    u64 packets_retransmitted_ = 0;
    f32 total_latency_ms_ = 0.0f;
    u64 latency_samples_ = 0;
    u64 connection_count_ = 0;

    std::chrono::steady_clock::time_point start_time_ =
        std::chrono::steady_clock::now();
};

} // namespace okn::network
