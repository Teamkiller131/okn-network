#include <doctest/doctest.h>
#include <okn/network/transport/quic.hpp>
#include <okn/network/network_types.hpp>
#include <vector>

using namespace okn::network;

TEST_CASE("okn::network::QuicStream - construction")
{
    QuicStream quic;
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - connect sets connected state")
{
    QuicStream quic;
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 4433;
    CHECK(quic.connect(addr));
    CHECK(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - send returns size when connected")
{
    QuicStream quic;
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 4433;
    quic.connect(addr);

    u8 data[] = {1, 2, 3, 4, 5};
    auto sent = quic.send(data, 5);
    CHECK(sent == 5);
}

TEST_CASE("okn::network::QuicStream - send returns 0 when disconnected")
{
    QuicStream quic;
    u8 data[] = {1, 2, 3};
    auto sent = quic.send(data, 3);
    CHECK(sent == 0);
}

TEST_CASE("okn::network::QuicStream - recv returns 0 when disconnected")
{
    QuicStream quic;
    u8 buf[256] = {};
    auto recvd = quic.recv(buf, sizeof(buf));
    CHECK(recvd == 0);
}

TEST_CASE("okn::network::QuicStream - close sets disconnected")
{
    QuicStream quic;
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 4433;
    quic.connect(addr);
    quic.close();
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - set_alpn does not throw")
{
    QuicStream quic;
    quic.set_alpn("h3");
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - connect twice")
{
    QuicStream quic;
    NetAddress a1{};
    a1.ip = 0x7F000001;
    a1.port = 4433;
    CHECK(quic.connect(a1));
    NetAddress a2{};
    a2.ip = 0x7F000001;
    a2.port = 8443;
    CHECK(quic.connect(a2));
    CHECK(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - double close does not crash")
{
    QuicStream quic;
    quic.close();
    quic.close();
    CHECK_FALSE(quic.is_connected());
}

TEST_CASE("okn::network::QuicStream - delete without connect")
{
    auto quic = std::make_unique<QuicStream>();
    quic.reset();
}
