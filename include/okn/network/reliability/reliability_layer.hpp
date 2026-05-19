#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>
#include <vector>

namespace okn::network {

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
        std::vector<u8> data;
        f32 time_sent;
        u32 retries;
    };

    std::vector<Pending> pending_send_;
    std::vector<u32> received_seqs_;
    u32 next_sequence_ = 0;
    u32 expected_sequence_ = 0;

    void send_ack(u32 sequence);
    void process_ack(u32 ack, u32 ack_bitfield);
};

} // namespace okn::network
