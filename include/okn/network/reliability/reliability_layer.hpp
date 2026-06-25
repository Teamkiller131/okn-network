#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>
#include <vector>
#include <unordered_map>

namespace okn::network {

// Reliable, ordered messaging over an unreliable datagram OR a reliable byte-stream
// ITransport.
//
// Guarantees for `reliable` sends: every message is delivered exactly once and in
// sequence order, even when the underlying transport drops, duplicates, reorders,
// coalesces, or splits packets. Out-of-order packets are held in a reorder buffer
// until the gap before them is filled; a 32-bit selective-ack bitfield retires many
// in-flight packets per ack and survives a lost ack; an adaptive RTO (RFC 6298 +
// Karn) sets retransmit timing from the measured RTT.
//
// recv() reads at most ONE transport frame per call (so it is safe over a blocking
// socket) but reassembles a BYTE STREAM: bytes are accumulated and parsed into whole
// frames by their length prefix, so TCP coalescing/splitting can't corrupt framing.
// It returns true only when it hands back the next in-order payload.
class ReliabilityLayer {
public:
    struct Config {
        u32 max_retries = 10;
        f32 resend_timeout = 0.1f;
        u32 window_size = 256;
    };

    explicit ReliabilityLayer(ITransport& transport);

    auto send(const void* data, usize size, bool reliable = true) -> u32;
    auto recv(void* buffer, usize size, u32& sequence) -> bool;
    void update(f32 delta_time);

    void configure(const Config& cfg);

    // The current adaptive retransmit timeout (seconds, in the caller's update()
    // time base) — starts at config.resend_timeout and tracks the measured RTT.
    [[nodiscard]] auto current_rto() const -> f32 { return rto_; }

    // The current congestion window: the max number of reliable packets allowed
    // in flight (unacked) at once. Grows on acks, halves on loss (AIMD).
    [[nodiscard]] auto current_cwnd() const -> u32 { return cwnd_; }

    // Connection liveness: send a framed keepalive, and read how long since ANY
    // frame last arrived from the peer (resets on every received frame).
    void send_keepalive();
    [[nodiscard]] auto time_since_last_recv() const -> f32 { return time_since_recv_; }

private:
    ITransport* transport_;
    Config config_;

    struct Pending {
        u32 sequence;
        std::vector<u8> data;   // the full framed packet, kept for retransmit
        f32 time_sent;          // time since the last (re)transmission — drives the RTO
        f32 age;                // time since the FIRST transmission — the RTT sample
        u32 retries;
    };

    std::vector<Pending> pending_send_;
    // Future (out-of-order) payloads held until expected_sequence_ reaches them.
    std::unordered_map<u32, std::vector<u8>> reorder_buffer_;
    // Byte-stream reassembly buffer (a no-op pass-through for whole-datagram UDP).
    std::vector<u8> rx_accum_;

    u32 next_sequence_ = 0;
    u32 expected_sequence_ = 0;

    // Receive history for selective acks: ack_latest_ = highest data sequence
    // seen; bit i of ack_history_ marks (ack_latest_ - 1 - i) as also received.
    u32 ack_latest_ = 0;
    u32 ack_history_ = 0;
    bool any_received_ = false;

    // Adaptive RTO (RFC 6298, Karn's algorithm): smoothed RTT + variance, only
    // sampled from packets acked on their FIRST transmission; doubled on timeout.
    f32 srtt_ = 0.0f;
    f32 rttvar_ = 0.0f;
    f32 rto_ = 0.1f;            // = config_.resend_timeout until the first RTT sample
    bool rtt_inited_ = false;

    f32 time_since_recv_ = 0.0f;   // time since the last frame from the peer (liveness)

    // Congestion control (simple AIMD): cwnd_ caps in-flight reliable packets;
    // excess sends wait in send_queue_ and flush as acks free the window.
    u32 cwnd_ = 32;
    std::vector<Pending> send_queue_;

    enum class FrameResult { Delivered, Consumed, NeedMore };
    void flush_send_queue();
    auto deliver_buffered(void* buffer, usize max_payload, u32& sequence) -> bool;
    auto process_one_frame(void* buffer, usize max_payload, u32& sequence) -> FrameResult;
    void send_ack();
    void process_ack(u32 ack, u32 ack_bitfield);
    void note_received(u32 sequence);
    void ack_pending(u32 sequence);
    void sample_rtt(f32 rtt);

    // Serial-number "greater": true if a is ahead of b within half the u32 space
    // (so it stays correct across the 2^32 sequence wraparound).
    static auto seq_greater(u32 a, u32 b) -> bool {
        return a != b && (a - b) < 0x80000000u;
    }
};

} // namespace okn::network
