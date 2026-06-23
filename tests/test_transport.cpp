#include <doctest/doctest.h>

#include <okn/network/network_types.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <okn/network/transport/tcp.hpp>
#include <okn/network/transport/udp.hpp>

#include <cstring>

using namespace okn::network;

// Regression for the null-impl_ bug: in the OKN_NET_HAS_ASIO build the UdpSocket
// and TcpStream constructors used to leave impl_ null, so the FIRST method call
// (is_bound / is_connected / bind / connect …) dereferenced a null pointer and
// crashed. These cases call those methods right after construction.

TEST_CASE("okn::network::UdpSocket - constructs without null-impl_ crash") {
    AsioAdapter adapter;
    UdpSocket sock(adapter);
    CHECK_FALSE(sock.is_bound());   // dereferences impl_ — must not crash
    CHECK(sock.local_port() == 0);
    sock.close();                   // also dereferences impl_
}

TEST_CASE("okn::network::TcpStream - constructs without null-impl_ crash") {
    AsioAdapter adapter;
    TcpStream stream(adapter);
    CHECK_FALSE(stream.is_connected());  // dereferences impl_ — must not crash
    stream.close();
}

#ifdef OKN_NET_HAS_ASIO
// With a real ASIO build, prove the UDP socket actually works end to end: bind a
// receiver to an OS-assigned port, send it a datagram from another socket, and
// read it back. Synchronous socket ops do not need adapter.run().
TEST_CASE("okn::network::UdpSocket - loopback datagram roundtrip") {
    AsioAdapter adapter;
    UdpSocket receiver(adapter);
    UdpSocket sender(adapter);

    REQUIRE(receiver.bind(0));               // ephemeral port
    const Port port = receiver.local_port();
    REQUIRE(port != 0);                      // bind() now records the actual port
    REQUIRE(sender.bind(0));

    NetAddress dst{};
    dst.ip = 0x7F000001;                     // 127.0.0.1
    dst.port = port;
    const char msg[] = "voidborne";

    // Send before recv: on loopback the kernel has the datagram buffered on the
    // receiver socket before send_to() returns, so the blocking recv_from()
    // below returns immediately for this single localhost datagram.
    const auto sent = sender.send_to(msg, sizeof(msg), dst);
    REQUIRE(sent == sizeof(msg));

    char buf[64] = {};
    NetAddress from{};
    const auto got = receiver.recv_from(buf, sizeof(buf), from);
    CHECK(got == sizeof(msg));
    CHECK(std::strcmp(buf, msg) == 0);
    CHECK(from.port == sender.local_port());  // datagram came from the sender
}
#endif
