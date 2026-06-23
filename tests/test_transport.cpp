#include <doctest/doctest.h>

#include <okn/network/network_types.hpp>
#include <okn/network/reliability/reliability_layer.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <okn/network/transport/tcp.hpp>
#include <okn/network/transport/transport.hpp>
#include <okn/network/transport/udp.hpp>

#include <cstring>
#include <memory>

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

// Real TCP server: listen, accept a connection from the backlog, and exchange
// data both ways on a single thread (the client connects before accept(), so the
// connection is already pending and accept() returns immediately — no deadlock).
TEST_CASE("okn::network::TcpAcceptor - loopback accept + bidirectional stream") {
    AsioAdapter adapter;
    TcpAcceptor server(adapter);
    REQUIRE(server.listen(0));                 // ephemeral port
    const Port port = server.local_port();
    REQUIRE(port != 0);

    TcpStream client(adapter);
    NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = port;
    REQUIRE(client.connect(addr));             // handshake completes into the backlog
    REQUIRE(client.is_connected());

    auto conn = server.accept();               // pulls the pending connection
    REQUIRE(conn != nullptr);
    REQUIRE(conn->is_connected());

    const char ping[] = "ping";
    CHECK(client.send(ping, 4) == 4);
    char buf[16] = {};
    CHECK(conn->recv(buf, sizeof(buf)) == 4);
    CHECK(std::strncmp(buf, "ping", 4) == 0);

    const char pong[] = "pong!";
    CHECK(conn->send(pong, 5) == 5);
    char buf2[16] = {};
    CHECK(client.recv(buf2, sizeof(buf2)) == 5);
    CHECK(std::strncmp(buf2, "pong!", 5) == 0);
}

// Reliability layer over LIVE UDP sockets (not the mock): A sends two reliable
// messages to B through a UdpTransport; B delivers them in order and acks each
// over the wire; A processes the acks. Proves the reliability stack works on real
// sockets end to end.
TEST_CASE("okn::network::ReliabilityLayer - reliable delivery over live UDP sockets") {
    auto adapter = std::make_shared<AsioAdapter>();
    auto a_sock = std::make_unique<UdpSocket>(*adapter);
    auto b_sock = std::make_unique<UdpSocket>(*adapter);
    REQUIRE(a_sock->bind(0));
    REQUIRE(b_sock->bind(0));

    NetAddress a_addr{};
    a_addr.ip = 0x7F000001;
    a_addr.port = a_sock->local_port();
    NetAddress b_addr{};
    b_addr.ip = 0x7F000001;
    b_addr.port = b_sock->local_port();

    UdpTransport a_tx(adapter, std::move(a_sock), b_addr);  // A -> B
    UdpTransport b_tx(adapter, std::move(b_sock), a_addr);  // B -> A
    ReliabilityLayer a_rel(a_tx);
    ReliabilityLayer b_rel(b_tx);

    for (u32 i = 0; i < 2; ++i) {
        const char* payload = (i == 0) ? "hello" : "world";
        const u32 seq = a_rel.send(payload, 5, true);
        CHECK(seq == i);

        u32 got_seq = 0;
        char buf[64] = {};
        const bool delivered = b_rel.recv(buf, sizeof(buf), got_seq);  // also acks over the wire
        CHECK(delivered);
        CHECK(got_seq == i);
        CHECK(std::strncmp(buf, payload, 5) == 0);

        // A receives B's ack (recv returns false for an ack frame) and clears the
        // pending entry, so a later update() won't retransmit.
        u32 ack_seq = 0;
        char ackbuf[64] = {};
        const bool was_data = a_rel.recv(ackbuf, sizeof(ackbuf), ack_seq);
        CHECK_FALSE(was_data);  // it was an ack, not data
    }
}
#endif
