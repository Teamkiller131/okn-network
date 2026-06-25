#include <okn/network/reliability/reliability_layer.hpp>
#include <okn/network/network_types.hpp>
#include <cstring>
#include <algorithm>

namespace okn::network {

ReliabilityLayer::ReliabilityLayer(ITransport& transport)
    : transport_(&transport)
{
}

void ReliabilityLayer::configure(const Config& cfg)
{
    config_ = cfg;
    rto_ = cfg.resend_timeout;          // initial RTO until the first RTT measurement
    if (rto_ < 0.001f) { rto_ = 0.001f; }   // clamp the seed so resend_timeout<=0 can't storm
    if (rto_ > 10.0f) { rto_ = 10.0f; }
}

auto ReliabilityLayer::send(const void* data, usize size, bool reliable) -> u32
{
    const u32 seq = next_sequence_++;

    FrameHeader header{};
    header.sequence = seq;
    header.payload_size = static_cast<u32>(size);

    const usize total_size = sizeof(FrameHeader) + size;
    std::vector<u8> send_buf(total_size);
    std::memcpy(send_buf.data(), &header, sizeof(FrameHeader));
    if (size > 0 && data != nullptr) {
        std::memcpy(send_buf.data() + sizeof(FrameHeader), data, size);
    }

    if (!reliable) {
        transport_->send(send_buf.data(), total_size);   // fire and forget
        return seq;
    }

    Pending pending{};
    pending.sequence = seq;
    pending.data = std::move(send_buf);   // keep the framed packet for retransmit
    pending.time_sent = 0.0f;
    pending.age = 0.0f;
    pending.retries = 0;

    if (pending_send_.size() < cwnd_) {
        transport_->send(pending.data.data(), pending.data.size());
        pending_send_.push_back(std::move(pending));
    } else {
        send_queue_.push_back(std::move(pending));   // window full — wait for room
    }
    return seq;
}

void ReliabilityLayer::flush_send_queue()
{
    while (!send_queue_.empty() && pending_send_.size() < cwnd_) {
        Pending p = std::move(send_queue_.front());
        send_queue_.erase(send_queue_.begin());
        transport_->send(p.data.data(), p.data.size());
        pending_send_.push_back(std::move(p));
    }
}

auto ReliabilityLayer::deliver_buffered(void* buffer, usize max_payload, u32& sequence) -> bool
{
    auto it = reorder_buffer_.find(expected_sequence_);
    if (it == reorder_buffer_.end()) { return false; }
    sequence = expected_sequence_;
    const std::vector<u8>& payload = it->second;
    const usize copy_size = std::min(payload.size(), max_payload);
    if (copy_size > 0 && buffer != nullptr) {
        std::memcpy(buffer, payload.data(), copy_size);
    }
    reorder_buffer_.erase(it);
    ++expected_sequence_;
    return true;
}

// Parse and act on ONE complete frame at the front of rx_accum_. Returns Delivered
// (an in-order payload was copied into buffer), Consumed (an ack / buffered future
// packet / duplicate was handled, nothing to deliver), or NeedMore (no complete
// frame yet — wait for more bytes).
auto ReliabilityLayer::process_one_frame(void* buffer, usize max_payload, u32& sequence)
    -> FrameResult
{
    if (rx_accum_.size() < sizeof(FrameHeader)) { return FrameResult::NeedMore; }

    FrameHeader header{};
    std::memcpy(&header, rx_accum_.data(), sizeof(FrameHeader));

    // Resync a corrupt/misaligned byte stream: drop a byte until the magic lines up.
    if (header.magic != FrameHeader{}.magic) {
        rx_accum_.erase(rx_accum_.begin());
        return FrameResult::Consumed;
    }

    const usize need = sizeof(FrameHeader) + static_cast<usize>(header.payload_size);
    if (rx_accum_.size() < need) { return FrameResult::NeedMore; }   // wait for the full frame

    const u8* payload = rx_accum_.data() + sizeof(FrameHeader);
    FrameResult result = FrameResult::Consumed;

    time_since_recv_ = 0.0f;   // a complete frame arrived from the peer (liveness)

    if ((header.flags & 0x02) != 0) {                // keepalive: liveness only
        // nothing to deliver, ack, or sequence
    } else if ((header.flags & 0x01) != 0) {         // ack frame
        process_ack(header.ack, header.ack_bitfield);
    } else if (header.sequence == expected_sequence_) {
        note_received(header.sequence);
        send_ack();
        const usize copy_size = std::min(static_cast<usize>(header.payload_size), max_payload);
        if (copy_size > 0 && buffer != nullptr) {
            std::memcpy(buffer, payload, copy_size);
        }
        sequence = header.sequence;
        ++expected_sequence_;
        result = FrameResult::Delivered;
    } else if (seq_greater(header.sequence, expected_sequence_)) {
        // Future packet: buffer + ack ONLY if it fits in the window. An out-of-window
        // packet is dropped WITHOUT acking, so the sender keeps it pending and
        // retransmits it once expected_sequence_ has advanced far enough.
        if ((header.sequence - expected_sequence_) < static_cast<u32>(config_.window_size)) {
            note_received(header.sequence);
            send_ack();
            reorder_buffer_.try_emplace(header.sequence,
                std::vector<u8>(payload, payload + header.payload_size));
        }
    } else {
        // Old/duplicate sequence already delivered: re-ack (in case the ack was lost)
        // but do not redeliver.
        note_received(header.sequence);
        send_ack();
    }

    rx_accum_.erase(rx_accum_.begin(), rx_accum_.begin() + need);
    return result;
}

auto ReliabilityLayer::recv(void* buffer, usize size, u32& sequence) -> bool
{
    if (size < sizeof(FrameHeader)) { return false; }
    const usize max_payload = size - sizeof(FrameHeader);

    // 1. A buffered packet that is now in order (no transport read).
    if (deliver_buffered(buffer, max_payload, sequence)) { return true; }

    // 2. Frames already sitting in the accumulator (no transport read).
    for (;;) {
        const FrameResult r = process_one_frame(buffer, max_payload, sequence);
        if (r == FrameResult::Delivered) { return true; }
        if (r == FrameResult::NeedMore) { break; }
        if (deliver_buffered(buffer, max_payload, sequence)) { return true; }
    }

    // 3. Exactly ONE transport read (so this is safe over a blocking socket), then
    //    process every complete frame the read produced.
    std::vector<u8> tmp(size);
    const usize received = transport_->recv(tmp.data(), size);
    if (received == 0) { return false; }
    rx_accum_.insert(rx_accum_.end(), tmp.begin(), tmp.begin() + received);

    for (;;) {
        const FrameResult r = process_one_frame(buffer, max_payload, sequence);
        if (r == FrameResult::Delivered) { return true; }
        if (r == FrameResult::NeedMore) { break; }
        if (deliver_buffered(buffer, max_payload, sequence)) { return true; }
    }
    return false;
}

void ReliabilityLayer::update(f32 delta_time)
{
    time_since_recv_ += delta_time;   // ages toward the liveness timeout

    bool lost = false;
    for (auto it = pending_send_.begin(); it != pending_send_.end();) {
        it->time_sent += delta_time;
        it->age += delta_time;        // total in-flight time, for the RTT sample

        if (it->time_sent >= rto_) {   // adaptive retransmit timeout
            if (it->retries >= config_.max_retries) {
                it = pending_send_.erase(it);
                continue;
            }
            it->retries++;
            it->time_sent = 0.0f;
            // RFC 6298 §5.5: back off the RTO on timeout, held until a fresh
            // (un-retransmitted) RTT sample recomputes it. Clamped to the ceiling.
            rto_ = (rto_ * 2.0f < 10.0f) ? (rto_ * 2.0f) : 10.0f;
            transport_->send(it->data.data(), it->data.size());
            lost = true;
        }
        ++it;
    }

    if (lost && cwnd_ > 4u) { cwnd_ /= 2u; }   // AIMD: halve the congestion window on loss
    flush_send_queue();                        // freed slots (decrease / give-ups) release queued
}

// Fold `sequence` into the receive history (ack_latest_ + ack_history_): bit i set
// == (ack_latest_ - 1 - i) was received, for i in 0..31.
void ReliabilityLayer::note_received(u32 sequence)
{
    if (!any_received_) {
        any_received_ = true;
        ack_latest_ = sequence;
        ack_history_ = 0;
        return;
    }
    if (seq_greater(sequence, ack_latest_)) {
        const u32 shift = sequence - ack_latest_;
        if (shift <= 32) {
            // The old latest moves to bit (shift-1); shift==32 lands it at bit 31
            // (avoid the undefined `<< 32` by zeroing the carried history).
            const u32 carried = (shift < 32) ? (ack_history_ << shift) : 0u;
            ack_history_ = carried | (1u << (shift - 1));
        } else {
            ack_history_ = 0;
        }
        ack_latest_ = sequence;
    } else if (sequence != ack_latest_) {
        const u32 back = ack_latest_ - sequence;   // 1-based distance into history
        if (back <= 32) {
            ack_history_ |= (1u << (back - 1));
        }
    }
}

void ReliabilityLayer::send_ack()
{
    FrameHeader ack_header{};
    ack_header.flags = 0x01;
    ack_header.ack = ack_latest_;
    ack_header.ack_bitfield = ack_history_;
    transport_->send(&ack_header, sizeof(FrameHeader));
}

void ReliabilityLayer::send_keepalive()
{
    FrameHeader keepalive{};
    keepalive.flags = 0x02;     // liveness probe — carries no payload or sequence
    transport_->send(&keepalive, sizeof(FrameHeader));
}

void ReliabilityLayer::ack_pending(u32 sequence)
{
    auto it = std::find_if(pending_send_.begin(), pending_send_.end(),
                           [sequence](const Pending& p) { return p.sequence == sequence; });
    if (it == pending_send_.end()) { return; }
    if (it->retries == 0) {           // Karn: only sample packets acked on first try
        sample_rtt(it->age);
    }
    pending_send_.erase(it);
    if (cwnd_ < 256u) { ++cwnd_; }    // AIMD: additive increase per acked packet
}

// RFC 6298 smoothed RTT / variance, then RTO = SRTT + 4*RTTVAR, clamped to a sane
// band so a near-zero or huge sample can't cause a retransmit storm or a stall.
void ReliabilityLayer::sample_rtt(f32 rtt)
{
    if (rtt <= 0.0f) { return; }
    if (!rtt_inited_) {
        srtt_ = rtt;
        rttvar_ = rtt * 0.5f;
        rtt_inited_ = true;
    } else {
        const f32 diff = (srtt_ > rtt) ? (srtt_ - rtt) : (rtt - srtt_);
        rttvar_ = 0.75f * rttvar_ + 0.25f * diff;
        srtt_ = 0.875f * srtt_ + 0.125f * rtt;
    }
    rto_ = srtt_ + 4.0f * rttvar_;
    if (rto_ < 0.001f) { rto_ = 0.001f; }
    if (rto_ > 10.0f) { rto_ = 10.0f; }
}

void ReliabilityLayer::process_ack(u32 ack, u32 ack_bitfield)
{
    ack_pending(ack);
    for (u32 i = 0; i < 32; ++i) {
        if ((ack_bitfield & (1u << i)) != 0) {
            ack_pending(ack - 1 - i);
        }
    }
    flush_send_queue();   // acks freed window slots — release any queued sends
}

} // namespace okn::network
