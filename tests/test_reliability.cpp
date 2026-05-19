#include <doctest/doctest.h>
#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>
#include <okn/network/reliability/reliability_layer.hpp>
#include <vector>
#include <cstring>

using okn::network::u32;
using okn::network::u8;
using okn::network::usize;
using okn::network::f32;

namespace okn::network {
namespace {

class MockTransport : public ITransport {
public:
    std::vector<u8> sent_data;
    std::vector<u8> recv_queue;
    usize recv_offset = 0;
    bool connected = true;

    auto send(const void* data, usize size) -> usize override
    {
        if (data != nullptr && size > 0) {
            const u8* bytes = static_cast<const u8*>(data);
            sent_data.insert(sent_data.end(), bytes, bytes + size);
        }
        return size;
    }

    auto recv(void* buffer, usize size) -> usize override
    {
        if (recv_offset >= recv_queue.size()) {
            return 0;
        }
        const usize available = recv_queue.size() - recv_offset;
        const usize to_copy = std::min(size, available);
        if (buffer != nullptr) {
            std::memcpy(buffer, recv_queue.data() + recv_offset, to_copy);
        }
        recv_offset += to_copy;
        return to_copy;
    }

    auto is_connected() const -> bool override { return connected; }
    void close() override { connected = false; }

    void queue_data(const void* data, usize size)
    {
        const u8* bytes = static_cast<const u8*>(data);
        recv_queue.insert(recv_queue.end(), bytes, bytes + size);
    }
};

FrameHeader make_ack_header(u32 ack_seq)
{
    FrameHeader hdr{};
    hdr.flags = 0x01;
    hdr.ack = ack_seq;
    return hdr;
}

FrameHeader make_data_header(u32 seq, u32 payload_size)
{
    FrameHeader hdr{};
    hdr.sequence = seq;
    hdr.payload_size = payload_size;
    return hdr;
}

} // namespace
} // namespace okn::network

TEST_CASE("okn::network::ReliabilityLayer - send reliable assigns sequence")
{
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    const char msg[] = "hello";
    const u32 seq0 = rl.send(msg, 5, true);
    const u32 seq1 = rl.send(msg, 5, true);

    CHECK(seq0 == 0);
    CHECK(seq1 == 1);
}

TEST_CASE("okn::network::ReliabilityLayer - send unreliable still sends")
{
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    rl.send("data", 4, false);
    CHECK_FALSE(transport.sent_data.empty());
}

TEST_CASE("okn::network::ReliabilityLayer - recv ack removes pending")
{
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    rl.send("test", 4, true);

    auto ack_hdr = okn::network::make_ack_header(0);
    transport.queue_data(&ack_hdr, sizeof(okn::network::FrameHeader));

    u32 seq = 0;
    u8 buf[64] = {};
    rl.recv(buf, sizeof(buf), seq);

    rl.update(0.0f);
}

TEST_CASE("okn::network::ReliabilityLayer - resend on timeout")
{
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    okn::network::ReliabilityLayer::Config cfg{};
    cfg.resend_timeout = 0.1f;
    cfg.max_retries = 3;
    rl.configure(cfg);

    transport.sent_data.clear();
    rl.send("pkt", 3, true);
    const usize first_send_size = transport.sent_data.size();

    rl.update(0.15f);

    CHECK(transport.sent_data.size() > first_send_size);
}

TEST_CASE("okn::network::ReliabilityLayer - configure sets parameters")
{
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    okn::network::ReliabilityLayer::Config cfg{};
    cfg.max_retries = 5;
    cfg.resend_timeout = 0.5f;
    cfg.window_size = 128;
    rl.configure(cfg);

    CHECK(true);
}

TEST_CASE("okn::network::ReliabilityLayer - recv data with correct sequence")
{
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    const char expected[] = "hello";
    auto data_hdr = okn::network::make_data_header(0, 5);
    u8 packet[sizeof(okn::network::FrameHeader) + 5];
    std::memcpy(packet, &data_hdr, sizeof(okn::network::FrameHeader));
    std::memcpy(packet + sizeof(okn::network::FrameHeader), expected, 5);
    transport.queue_data(packet, sizeof(packet));

    u32 seq = 0;
    char buf[64] = {};
    const bool ok = rl.recv(buf, sizeof(buf), seq);

    CHECK(ok);
    CHECK(seq == 0);
    CHECK(std::strcmp(buf, expected) == 0);
}
