#pragma once

// Test/dev-only in-memory transports. FaultyLink is the deterministic hostile channel
// the reliability suite proves itself against — promoted out of test_reliability.cpp so
// replication demos and the record/replay harness can reuse it. NOT a shipping
// transport: no threads, no sockets, no clock — fully deterministic by construction
// (pure modulo arithmetic, no RNG), which is exactly what a replay gate needs.

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>

#include <cstring>
#include <vector>

namespace okn::network::testkit {

// A bidirectional in-memory link between two peers that deterministically DROPS
// (every 3rd) and REORDERS (delays every other) data frames, to prove reliable
// in-order delivery over a hostile channel (not just a clean loopback). One send ==
// one whole frame (UDP datagram semantics). Acks pass cleanly so a test isolates
// data loss/reorder recovery.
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
            if (read_pos >= inbox.size()) { return 0; }
            const std::vector<u8>& f = inbox[read_pos++];
            const usize c = n < f.size() ? n : f.size();
            if (b != nullptr) { std::memcpy(b, f.data(), c); }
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

    auto endpoint(int side) -> Endpoint& { return side == 0 ? a : b; }

    void deliver(int to_side, const u8* d, usize n) {
        FrameHeader h{};
        if (n >= sizeof(h)) { std::memcpy(&h, d, sizeof(h)); }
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

} // namespace okn::network::testkit
