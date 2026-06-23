#include <doctest/doctest.h>
#include <okn/network/transport/quic.hpp>
#include <okn/network/network_types.hpp>
#include <memory>
#include <vector>

using namespace okn::network;

// QUIC requires msquic, which is not wired into this build. QuicStream therefore
// reports honestly that it is unavailable (connect() fails, no I/O) — callers use
// the TCP/UDP transport + ReliabilityLayer instead. These tests assert that
// honest contract rather than the previous always-"connected" placeholder.

TEST_CASE("okn::network::QuicStream - construction is disconnected") {
    QuicStream quic;
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - connect reports unavailable without msquic") {
    QuicStream quic;
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 4433;
    CHECK_FALSE(quic.connect(addr));   // QUIC not available -> no connection
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - send/recv are no-ops while unavailable") {
    QuicStream quic;
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 4433;
    quic.connect(addr);  // fails (unavailable)

    u8 data[] = {1, 2, 3, 4, 5};
    CHECK(quic.send(data, 5) == 0);    // never connected -> nothing sent
    u8 buf[256] = {};
    CHECK(quic.recv(buf, sizeof(buf)) == 0);
}

TEST_CASE("okn::network::QuicStream - send returns 0 when disconnected") {
    QuicStream quic;
    u8 data[] = {1, 2, 3};
    CHECK(quic.send(data, 3) == 0);
}

TEST_CASE("okn::network::QuicStream - recv returns 0 when disconnected") {
    QuicStream quic;
    u8 buf[256] = {};
    CHECK(quic.recv(buf, sizeof(buf)) == 0);
}

TEST_CASE("okn::network::QuicStream - close stays disconnected") {
    QuicStream quic;
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 4433;
    quic.connect(addr);
    quic.close();
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - set_alpn does not throw") {
    QuicStream quic;
    quic.set_alpn("h3");
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - connect twice stays unavailable") {
    QuicStream quic;
    NetAddress a1{};
    a1.ip = 0x7F000001;
    a1.port = 4433;
    CHECK_FALSE(quic.connect(a1));
    NetAddress a2{};
    a2.ip = 0x7F000001;
    a2.port = 8443;
    CHECK_FALSE(quic.connect(a2));
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - double close does not crash") {
    QuicStream quic;
    quic.close();
    quic.close();
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - delete without connect") {
    auto quic = std::make_unique<QuicStream>();
    quic.reset();
}
