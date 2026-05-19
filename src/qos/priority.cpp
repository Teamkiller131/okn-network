#include <okn/network/qos/priority.hpp>
#include <cstring>
#include <utility>

namespace okn::network {

auto PriorityQueue::push(const void* data, usize size, PriorityLevel level) -> bool
{
    if (size == 0 || data == nullptr) return false;

    u8 idx = static_cast<u8>(level);
    if (idx >= 3) return false;

    PriorityPacket pkt;
    const auto* bytes = static_cast<const u8*>(data);
    pkt.data.assign(bytes, bytes + size);
    pkt.level = level;
    pkt.sequence = next_sequence_++;

    queues_[idx].packets.push(std::move(pkt));
    ++total_size_;
    return true;
}

auto PriorityQueue::pop(PriorityPacket& out_packet) -> bool
{
    for (int i = 2; i >= 0; --i) {
        if (!queues_[i].packets.empty()) {
            out_packet = queues_[i].packets.front();
            queues_[i].packets.pop();
            --total_size_;
            return true;
        }
    }
    return false;
}

auto PriorityQueue::peek(PriorityPacket& out_packet) const -> bool
{
    for (int i = 2; i >= 0; --i) {
        if (!queues_[i].packets.empty()) {
            out_packet = queues_[i].packets.front();
            return true;
        }
    }
    return false;
}

auto PriorityQueue::empty() const -> bool
{
    return total_size_ == 0;
}

auto PriorityQueue::size() const -> usize
{
    return total_size_;
}

void PriorityQueue::clear()
{
    for (int i = 0; i < 3; ++i) {
        while (!queues_[i].packets.empty()) {
            queues_[i].packets.pop();
        }
    }
    total_size_ = 0;
    next_sequence_ = 0;
}

} // namespace okn::network
