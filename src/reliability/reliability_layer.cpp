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

    if (reliable) {
        Pending pending{};
        pending.sequence = seq;
        pending.data = send_buf;     // keep the framed packet for retransmit
        pending.time_sent = 0.0f;
        pending.retries = 0;
        pending_send_.push_back(std::move(pending));
    }

    transport_->send(send_buf.data(), total_size);
    return seq;
}

auto ReliabilityLayer::recv(void* buffer, usize size, u32& sequence) -> bool
{
    if (size < sizeof(FrameHeader)) {
        return false;
    }
    const usize max_payload = size - sizeof(FrameHeader);

    // 1. Release a buffered packet that is now in order (no transport read), so a
    //    gap filled by a retransmit drains everything queued behind it across
    //    successive recv() calls.
    if (auto it = reorder_buffer_.find(expected_sequence_); it != reorder_buffer_.end()) {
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

    // 2. Read exactly one frame from the transport.
    std::vector<u8> recv_buf(size);
    const usize received = transport_->recv(recv_buf.data(), size);
    if (received < sizeof(FrameHeader)) {
        return false;
    }

    FrameHeader header{};
    std::memcpy(&header, recv_buf.data(), sizeof(FrameHeader));
    sequence = header.sequence;

    if ((header.flags & 0x01) != 0) {           // ack frame
        process_ack(header.ack, header.ack_bitfield);
        return false;
    }

    // Acknowledge every data frame we see (even duplicates / out-of-order) so the
    // sender can retire it; fold it into the selective-ack bitfield.
    note_received(header.sequence);
    send_ack();

    const usize payload_size =
        std::min(static_cast<usize>(header.payload_size), received - sizeof(FrameHeader));
    const u8* src = recv_buf.data() + sizeof(FrameHeader);

    if (header.sequence == expected_sequence_) {
        const usize copy_size = std::min(payload_size, max_payload);
        if (copy_size > 0 && buffer != nullptr) {
            std::memcpy(buffer, src, copy_size);
        }
        ++expected_sequence_;
        return true;
    }

    // Future packet within the window: hold it for in-order delivery later.
    if (seq_greater(header.sequence, expected_sequence_) &&
        (header.sequence - expected_sequence_) <= static_cast<u32>(config_.window_size)) {
        reorder_buffer_.try_emplace(header.sequence,
                                    std::vector<u8>(src, src + payload_size));
    }
    // Otherwise an old/duplicate sequence already delivered — drop it.
    return false;
}

void ReliabilityLayer::update(f32 delta_time)
{
    for (auto it = pending_send_.begin(); it != pending_send_.end();) {
        it->time_sent += delta_time;

        if (it->time_sent >= config_.resend_timeout) {
            if (it->retries >= config_.max_retries) {
                it = pending_send_.erase(it);
                continue;
            }
            it->retries++;
            it->time_sent = 0.0f;
            transport_->send(it->data.data(), it->data.size());
        }
        ++it;
    }
}

// Fold `sequence` into the receive history (ack_latest_ + ack_history_) using the
// classic ack-bitfield scheme: bit i set == (ack_latest_ - 1 - i) was received.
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
        if (shift < 32) {
            ack_history_ = (ack_history_ << shift) | (1u << (shift - 1));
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

void ReliabilityLayer::ack_pending(u32 sequence)
{
    pending_send_.erase(
        std::remove_if(pending_send_.begin(), pending_send_.end(),
            [sequence](const Pending& p) { return p.sequence == sequence; }),
        pending_send_.end());
}

void ReliabilityLayer::process_ack(u32 ack, u32 ack_bitfield)
{
    ack_pending(ack);
    for (u32 i = 0; i < 32; ++i) {
        if ((ack_bitfield & (1u << i)) != 0) {
            ack_pending(ack - 1 - i);
        }
    }
}

} // namespace okn::network
