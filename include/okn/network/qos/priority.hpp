#pragma once

#include <okn/network/network_types.hpp>
#include <vector>
#include <queue>

namespace okn::network {

enum class PriorityLevel : u8 {
    low = 0,
    normal = 1,
    high = 2,
    count = 3
};

struct PriorityPacket {
    std::vector<u8> data;
    PriorityLevel level = PriorityLevel::normal;
    u64 sequence = 0;
};

class PriorityQueue {
public:
    PriorityQueue() = default;

    auto push(const void* data, usize size, PriorityLevel level) -> bool;
    auto pop(PriorityPacket& out_packet) -> bool;
    auto peek(PriorityPacket& out_packet) const -> bool;
    auto empty() const -> bool;
    auto size() const -> usize;
    void clear();

private:
    struct LevelQueue {
        std::queue<PriorityPacket> packets;
    };

    LevelQueue queues_[3];
    usize total_size_ = 0;
    u64 next_sequence_ = 0;
};

} // namespace okn::network
