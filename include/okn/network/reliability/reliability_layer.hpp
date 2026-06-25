#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>
#include <vector>
#include <unordered_map>

namespace okn::network {

// Reliable, ordered messaging over an unreliable datagram ITransport.
//
// Guarantees for `reliable` sends: every message is delivered exactly once and
// in sequence order, even when the underlying transport drops, duplicates, or
// reorders packets. Out-of-order packets are held in a reorder buffer until the
// gap before them is filled (by the original or a retransmit); acks are
// cumulative+selective via a 32-bit bitfield so one ack frame can clear many
// in-flight packets and a lost ack is recovered by the next one.
//
// `recv()` reads at most ONE transport frame per call (so it is safe over a
// blocking socket): it returns true only when it hands back the next in-order
// payload — either freshly arrived or released from the reorder buffer.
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

private:
    ITransport* transport_;
    Config config_;

    struct Pending {
        u32 sequence;
        std::vector<u8> data;   // the full framed packet, kept for retransmit
        f32 time_sent;
        u32 retries;
    };

    std::vector<Pending> pending_send_;
    // Future (out-of-order) payloads held until expected_sequence_ reaches them.
    std::unordered_map<u32, std::vector<u8>> reorder_buffer_;

    u32 next_sequence_ = 0;
    u32 expected_sequence_ = 0;

    // Receive history for selective acks: ack_latest_ = highest data sequence
    // seen; bit i of ack_history_ marks (ack_latest_ - 1 - i) as also received.
    u32 ack_latest_ = 0;
    u32 ack_history_ = 0;
    bool any_received_ = false;

    void send_ack();
    void process_ack(u32 ack, u32 ack_bitfield);
    void note_received(u32 sequence);
    void ack_pending(u32 sequence);

    // Serial-number "greater": true if a is ahead of b within half the u32 space
    // (so it stays correct across the 2^32 sequence wraparound).
    static auto seq_greater(u32 a, u32 b) -> bool {
        return a != b && (a - b) < 0x80000000u;
    }
};

} // namespace okn::network
