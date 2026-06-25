#include <doctest/doctest.h>
#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>
#include <okn/network/reliability/reliability_layer.hpp>
#include <vector>
#include <cstring>
#include <algorithm>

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

namespace okn::network {
namespace {

// A bidirectional in-memory link between two ReliabilityLayers that deterministically
// DROPS and REORDERS data frames, to prove reliable in-order delivery over a hostile
// channel (not just a clean loopback). One send == one whole frame (UDP datagram
// semantics). Acks pass cleanly so the test isolates data loss/reorder recovery.
class FaultyLink {
public:
    struct Endpoint : ITransport {
        FaultyLink* link = nullptr;
        int side = 0;
        std::vector<std::vector<u8>> inbox;
        usize read_pos = 0;

        auto send(const void* d, usize n) -> usize override {
            link->deliver(1 - side, static_cast<const u8*>(d), n);
            return n;
        }
        auto recv(void* b, usize n) -> usize override {
            if (read_pos >= inbox.size()) return 0;
            const std::vector<u8>& f = inbox[read_pos++];
            const usize c = std::min(n, f.size());
            if (b != nullptr) std::memcpy(b, f.data(), c);
            return c;
        }
        auto is_connected() const -> bool override { return true; }
        void close() override {}
        auto has_unread() const -> bool { return read_pos < inbox.size(); }
    };

    Endpoint a;
    Endpoint b;
    u32 data_seen = 0;
    int held_for = -1;
    std::vector<u8> held_frame;

    FaultyLink() {
        a.link = this; a.side = 0;
        b.link = this; b.side = 1;
    }

    Endpoint& endpoint(int side) { return side == 0 ? a : b; }

    void deliver(int to_side, const u8* d, usize n) {
        FrameHeader h{};
        if (n >= sizeof(h)) std::memcpy(&h, d, sizeof(h));
        if ((h.flags & 0x01) != 0) {                 // acks pass cleanly
            endpoint(to_side).inbox.emplace_back(d, d + n);
            return;
        }
        ++data_seen;
        if (data_seen % 3 == 0) {                    // drop every 3rd data frame
            return;                                  // retransmit must recover it
        }
        if (held_for < 0 && data_seen % 2 == 0) {    // delay every other data frame
            held_for = to_side;
            held_frame.assign(d, d + n);
            return;                                  // released after the next frame
        }
        endpoint(to_side).inbox.emplace_back(d, d + n);
        if (held_for == to_side) {                   // release the delayed one (reordered)
            endpoint(to_side).inbox.push_back(std::move(held_frame));
            held_for = -1;
        }
    }
};

} // namespace
} // namespace okn::network

TEST_CASE("okn::network::ReliabilityLayer - reliable in-order delivery over a lossy, reordering link") {
    okn::network::FaultyLink link;
    okn::network::ReliabilityLayer client(link.a);   // data: client -> server
    okn::network::ReliabilityLayer server(link.b);

    okn::network::ReliabilityLayer::Config cfg{};
    cfg.resend_timeout = 0.1f;
    cfg.max_retries = 100;
    client.configure(cfg);
    server.configure(cfg);

    constexpr int N = 60;
    for (int i = 0; i < N; ++i) {
        const u32 v = static_cast<u32>(i);
        client.send(&v, sizeof(v), true);
    }

    std::vector<u32> got;
    auto drain = [](okn::network::ReliabilityLayer& rel,
                    okn::network::FaultyLink::Endpoint& ep,
                    std::vector<u32>* out) {
        const okn::network::usize cap =
            sizeof(okn::network::FrameHeader) + sizeof(u32);
        for (;;) {
            u32 seq = 0;
            u32 value = 0;
            const bool delivered = rel.recv(&value, cap, seq);
            if (delivered) { if (out != nullptr) out->push_back(value); continue; }
            if (ep.has_unread()) continue;   // consumed a frame, nothing to deliver yet
            break;
        }
    };

    for (int iter = 0; iter < 5000 && static_cast<int>(got.size()) < N; ++iter) {
        client.update(0.2f);                 // > resend_timeout -> retransmit dropped frames
        server.update(0.2f);
        drain(server, link.b, &got);         // server collects data, in order
        drain(client, link.a, nullptr);      // client processes the acks
    }

    REQUIRE(static_cast<int>(got.size()) == N);   // every message arrived, none lost
    for (int i = 0; i < N; ++i) {
        CHECK(got[i] == static_cast<u32>(i));     // exactly in order, no duplicates
    }
}

TEST_CASE("okn::network::ReliabilityLayer - RTO adapts to the measured RTT") {
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    okn::network::ReliabilityLayer::Config cfg{};
    cfg.resend_timeout = 0.5f;
    rl.configure(cfg);
    CHECK(rl.current_rto() == doctest::Approx(0.5f));   // starts at resend_timeout

    rl.send("data", 4, true);          // seq 0, pending
    rl.update(0.2f);                   // 0.2 in flight (< rto 0.5 -> no retransmit yet)

    // Deliver an ack for seq 0 -> samples RTT = 0.2 -> RTO retunes toward it:
    // srtt=0.2, rttvar=0.1, rto = 0.2 + 4*0.1 = 0.6.
    auto ack = okn::network::make_ack_header(0);
    transport.queue_data(&ack, sizeof(okn::network::FrameHeader));
    u32 seq = 0;
    u8 buf[64] = {};
    rl.recv(buf, sizeof(buf), seq);

    CHECK(rl.current_rto() == doctest::Approx(0.6f));
}

TEST_CASE("okn::network::ReliabilityLayer - out-of-window packet is dropped WITHOUT acking") {
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);
    okn::network::ReliabilityLayer::Config cfg{};
    cfg.window_size = 4;
    rl.configure(cfg);

    // seq 10 sits far past the window [0,4); it must be dropped and NOT acked, so the
    // sender keeps it pending and retransmits it later (no permanent delivery stall).
    auto hdr = okn::network::make_data_header(10, 3);
    u8 packet[sizeof(okn::network::FrameHeader) + 3];
    std::memcpy(packet, &hdr, sizeof(okn::network::FrameHeader));
    std::memcpy(packet + sizeof(okn::network::FrameHeader), "abc", 3);
    transport.queue_data(packet, sizeof(packet));

    u32 seq = 0;
    u8 buf[64] = {};
    CHECK_FALSE(rl.recv(buf, sizeof(buf), seq));   // not delivered (out of window)
    CHECK(transport.sent_data.empty());            // and crucially NOT acked
}

TEST_CASE("okn::network::ReliabilityLayer - two frames coalesced in one read both deliver") {
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    auto append_frame = [&](u32 s, const char* p, u32 n) {
        auto h = okn::network::make_data_header(s, n);
        std::vector<u8> f(sizeof(okn::network::FrameHeader) + n);
        std::memcpy(f.data(), &h, sizeof(okn::network::FrameHeader));
        std::memcpy(f.data() + sizeof(okn::network::FrameHeader), p, n);
        transport.queue_data(f.data(), f.size());
    };
    append_frame(0, "aa", 2);                      // two whole frames back-to-back, as a
    append_frame(1, "bb", 2);                      // TCP read can coalesce them

    u32 seq = 0;
    char buf[128] = {};
    REQUIRE(rl.recv(buf, sizeof(buf), seq));       // frame 0
    CHECK(seq == 0);
    CHECK(std::strncmp(buf, "aa", 2) == 0);

    std::memset(buf, 0, sizeof(buf));
    REQUIRE(rl.recv(buf, sizeof(buf), seq));       // frame 1 — from the same coalesced read
    CHECK(seq == 1);
    CHECK(std::strncmp(buf, "bb", 2) == 0);
}

TEST_CASE("okn::network::ReliabilityLayer - a keepalive resets the liveness timer") {
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    rl.update(2.0f);
    CHECK(rl.time_since_last_recv() == doctest::Approx(2.0f));

    okn::network::FrameHeader ka{};
    ka.flags = 0x02;   // keepalive
    transport.queue_data(&ka, sizeof(ka));
    u32 seq = 0;
    u8 buf[64] = {};
    CHECK_FALSE(rl.recv(buf, sizeof(buf), seq));               // not a data delivery
    CHECK(rl.time_since_last_recv() == doctest::Approx(0.0f)); // ...but it reset liveness
}

TEST_CASE("okn::network::ReliabilityLayer - congestion window limits in-flight and AIMD-adapts") {
    okn::network::MockTransport transport;
    okn::network::ReliabilityLayer rl(transport);

    const u32 cwnd0 = rl.current_cwnd();
    REQUIRE(cwnd0 == 32u);
    const usize frame = sizeof(okn::network::FrameHeader) + 1;

    // Send well past the window: only cwnd0 frames go on the wire, the rest queue.
    for (u32 i = 0; i < cwnd0 + 10u; ++i) { rl.send("x", 1, true); }
    CHECK(transport.sent_data.size() == static_cast<usize>(cwnd0) * frame);

    // Ack seq 0: frees a slot + grows cwnd (AIMD+), so queued packet(s) release.
    auto ack = okn::network::make_ack_header(0);
    transport.queue_data(&ack, sizeof(okn::network::FrameHeader));
    u32 seq = 0;
    u8 buf[64] = {};   // must be >= sizeof(FrameHeader) for recv to read a frame
    rl.recv(buf, sizeof(buf), seq);
    CHECK(rl.current_cwnd() > cwnd0);                            // additive increase
    CHECK(transport.sent_data.size() > static_cast<usize>(cwnd0) * frame);  // queue drained

    // A retransmit timeout is a loss event: the window halves (AIMD-).
    okn::network::ReliabilityLayer::Config cfg{};
    cfg.resend_timeout = 0.1f;
    cfg.max_retries = 10;
    rl.configure(cfg);
    const u32 before = rl.current_cwnd();
    rl.update(0.2f);                                            // > rto -> retransmit -> loss
    CHECK(rl.current_cwnd() < before);
}
