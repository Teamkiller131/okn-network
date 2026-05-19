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

    if (reliable) {
        Pending pending{};
        pending.sequence = seq;
        pending.data.resize(sizeof(FrameHeader) + size);
        pending.time_sent = 0.0f;
        pending.retries = 0;

        std::memcpy(pending.data.data(), &header, sizeof(FrameHeader));
        if (size > 0 && data != nullptr) {
            std::memcpy(pending.data.data() + sizeof(FrameHeader), data, size);
        }

        pending_send_.push_back(std::move(pending));
    }

    const usize total_size = sizeof(FrameHeader) + size;
    std::vector<u8> send_buf(total_size);
    std::memcpy(send_buf.data(), &header, sizeof(FrameHeader));
    if (size > 0 && data != nullptr) {
        std::memcpy(send_buf.data() + sizeof(FrameHeader), data, size);
    }

    transport_->send(send_buf.data(), total_size);
    return seq;
}

auto ReliabilityLayer::recv(void* buffer, usize size, u32& sequence) -> bool
{
    if (size < sizeof(FrameHeader)) {
        return false;
    }

    std::vector<u8> recv_buf(size);
    const usize received = transport_->recv(recv_buf.data(), size);
    if (received < sizeof(FrameHeader)) {
        return false;
    }

    FrameHeader header{};
    std::memcpy(&header, recv_buf.data(), sizeof(FrameHeader));

    sequence = header.sequence;

    const bool is_ack = (header.flags & 0x01) != 0;
    if (is_ack) {
        process_ack(header.ack, header.ack_bitfield);
        return false;
    }

    if (header.sequence != expected_sequence_) {
        return false;
    }

    send_ack(header.sequence);

    received_seqs_.push_back(header.sequence);
    if (received_seqs_.size() > static_cast<usize>(config_.window_size)) {
        received_seqs_.erase(received_seqs_.begin());
    }

    expected_sequence_ = header.sequence + 1;

    const usize payload_size = static_cast<usize>(header.payload_size);
    const usize copy_size = std::min(payload_size, size - sizeof(FrameHeader));
    if (copy_size > 0 && buffer != nullptr) {
        const u8* src = recv_buf.data() + sizeof(FrameHeader);
        std::memcpy(buffer, src, copy_size);
    }

    return true;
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

            const FrameHeader* header = reinterpret_cast<const FrameHeader*>(it->data.data());
            const usize total_size = sizeof(FrameHeader) + static_cast<usize>(header->payload_size);
            transport_->send(it->data.data(), total_size);
        }

        ++it;
    }
}

void ReliabilityLayer::send_ack(u32 sequence)
{
    FrameHeader ack_header{};
    ack_header.flags = 0x01;
    ack_header.ack = sequence;

    transport_->send(&ack_header, sizeof(FrameHeader));
}

void ReliabilityLayer::process_ack(u32 ack, u32 /*ack_bitfield*/)
{
    pending_send_.erase(
        std::remove_if(pending_send_.begin(), pending_send_.end(),
            [ack](const Pending& p) { return p.sequence == ack; }),
        pending_send_.end());
}

} // namespace okn::network
