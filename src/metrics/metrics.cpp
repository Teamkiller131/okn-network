#include <okn/network/metrics/metrics.hpp>
#include <algorithm>

namespace okn::network {

void NetworkMetrics::record_send(usize bytes)
{
    bytes_sent_ += bytes;
    ++packets_sent_;
}

void NetworkMetrics::record_recv(usize bytes)
{
    bytes_recv_ += bytes;
    ++packets_recv_;
}

void NetworkMetrics::record_packet_sent()
{
    ++packets_sent_;
}

void NetworkMetrics::record_packet_recv()
{
    ++packets_recv_;
}

void NetworkMetrics::record_packet_lost()
{
    ++packets_lost_;
}

void NetworkMetrics::record_packet_retransmit()
{
    ++packets_retransmitted_;
}

void NetworkMetrics::record_latency(f32 ms)
{
    total_latency_ms_ += ms;
    ++latency_samples_;
}

void NetworkMetrics::set_connection_count(u64 count)
{
    connection_count_ = count;
}

auto NetworkMetrics::snapshot() const -> Snapshot
{
    Snapshot snap;
    snap.bytes_sent = bytes_sent_;
    snap.bytes_recv = bytes_recv_;
    snap.packets_sent = packets_sent_;
    snap.packets_recv = packets_recv_;
    snap.packets_lost = packets_lost_;
    snap.packets_retransmitted = packets_retransmitted_;
    snap.connection_count = connection_count_;

    if (latency_samples_ > 0) {
        snap.avg_latency_ms = total_latency_ms_ / static_cast<f32>(latency_samples_);
    }

    auto now = std::chrono::steady_clock::now();
    f32 elapsed = std::chrono::duration<f32>(now - start_time_).count();
    if (elapsed > 0.0f) {
        snap.throughput_send_bps = static_cast<f32>(bytes_sent_ * 8) / elapsed;
        snap.throughput_recv_bps = static_cast<f32>(bytes_recv_ * 8) / elapsed;
    }

    u64 total_sent = packets_sent_;
    u64 total_lost = packets_lost_;
    if (total_sent + total_lost > 0) {
        snap.loss_rate = static_cast<f32>(total_lost) /
                         static_cast<f32>(total_sent + total_lost) * 100.0f;
    }

    auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();
    snap.timestamp_ms = static_cast<u64>(now_ms);

    return snap;
}

void NetworkMetrics::reset()
{
    bytes_sent_ = 0;
    bytes_recv_ = 0;
    packets_sent_ = 0;
    packets_recv_ = 0;
    packets_lost_ = 0;
    packets_retransmitted_ = 0;
    total_latency_ms_ = 0.0f;
    latency_samples_ = 0;
    connection_count_ = 0;
    start_time_ = std::chrono::steady_clock::now();
}

} // namespace okn::network
