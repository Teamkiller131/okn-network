#include <doctest/doctest.h>
#include <okn/network/network_types.hpp>
#include <okn/network/session/session.hpp>
#include <string>
#include <vector>
#include <cstring>

TEST_CASE("okn::network::Session - default construction")
{
    okn::network::Session session;
    CHECK_FALSE(session.is_server());
    CHECK(session.client_count() == 0);
}

TEST_CASE("okn::network::Session - create_server")
{
    okn::network::Session session;
    const bool ok = session.create_server(0);   // ephemeral port (always available)
    CHECK(ok);
    CHECK(session.is_server());
    CHECK(session.local_port() != 0);            // really bound + listening
}

TEST_CASE("okn::network::Session - connect_to sets client mode")
{
    okn::network::Session session;
    okn::network::NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 19999;

    session.connect_to(addr);
    CHECK_FALSE(session.is_server());
}

TEST_CASE("okn::network::Session - disconnect after attempted connect")
{
    okn::network::Session session;
    okn::network::NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = 9999;

    session.connect_to(addr);
    session.disconnect();
    CHECK_FALSE(session.is_server());
}

TEST_CASE("okn::network::Session - send returns false without active connection")
{
    okn::network::Session session;
    const char data[] = "test";
    const bool sent = session.send(data, 4, false);
    CHECK_FALSE(sent);
}

TEST_CASE("okn::network::Session - recv returns false without active connection")
{
    okn::network::Session session;
    char buf[64] = {};
    const bool ok = session.recv(buf, sizeof(buf));
    CHECK_FALSE(ok);
}

TEST_CASE("okn::network::Session - update on fresh session does not crash")
{
    okn::network::Session session;
    session.update(0.016f);
    session.update(0.016f);
}

TEST_CASE("okn::network::Session - create_server creates acceptor")
{
    okn::network::Session session;
    CHECK_FALSE(session.is_server());
    session.create_server(0);
    CHECK(session.is_server());
    CHECK(session.client_count() == 0);
}

#ifdef OKN_NET_HAS_ASIO
// The real thing: a server binds an ephemeral port, a client connects over actual
// TCP loopback sockets, the server accepts it, and they exchange reliable messages
// both ways — proving okn-network is genuinely "online", not just loopback unit bits.
TEST_CASE("okn::network::Session - client connects to server and exchanges messages online")
{
    okn::network::Session server;
    REQUIRE(server.create_server(0));
    const okn::network::Port port = server.local_port();
    REQUIRE(port != 0);

    okn::network::Session client;
    okn::network::NetAddress addr{};
    addr.ip = 0x7F000001;                        // 127.0.0.1
    addr.port = port;
    REQUIRE(client.connect_to(addr));            // real TCP handshake
    CHECK_FALSE(client.is_server());

    std::vector<std::string> server_got;
    std::vector<std::string> client_got;
    auto step = [&]() {
        server.update(0.0f);                     // server accepts + ticks clients
        client.update(0.0f);
        char buf[128];
        std::memset(buf, 0, sizeof(buf));
        if (server.recv(buf, sizeof(buf))) server_got.emplace_back(buf);
        std::memset(buf, 0, sizeof(buf));
        if (client.recv(buf, sizeof(buf))) client_got.emplace_back(buf);
    };

    // Server picks up the pending connection.
    for (int i = 0; i < 20000 && server.client_count() == 0; ++i) step();
    REQUIRE(server.client_count() == 1);

    // Client -> server.
    REQUIRE(client.send("ping", 4, true));
    for (int i = 0; i < 20000 && server_got.empty(); ++i) step();
    REQUIRE(server_got.size() >= 1);
    CHECK(server_got[0] == "ping");

    // Let the in-flight ack drain so it can't coalesce with the next frame on the
    // TCP byte stream.
    for (int i = 0; i < 200; ++i) step();

    // Server -> client.
    REQUIRE(server.send("pong!", 5, true));
    for (int i = 0; i < 20000 && client_got.empty(); ++i) step();
    REQUIRE(client_got.size() >= 1);
    CHECK(client_got[0] == "pong!");

    server.disconnect();
    client.disconnect();
}

// Keepalive/liveness: while both ends are pumped, keepalives keep the connection
// alive past the timeout; once a client goes silent the server drops it.
TEST_CASE("okn::network::Session - keepalives keep a link alive and drop a dead client") {
    okn::network::Session server;
    REQUIRE(server.create_server(0));
    okn::network::Session client;
    okn::network::NetAddress addr{};
    addr.ip = 0x7F000001;
    addr.port = server.local_port();
    REQUIRE(client.connect_to(addr));

    char buf[64];
    auto drain = [&](okn::network::Session& s) {
        for (int k = 0; k < 16; ++k) { (void)s.recv(buf, sizeof(buf)); }
    };
    auto pump_both = [&]() {
        server.update(0.5f);
        client.update(0.5f);
        drain(server);
        drain(client);
    };

    for (int i = 0; i < 200 && server.client_count() == 0; ++i) { pump_both(); }
    REQUIRE(server.client_count() == 1);

    // Both pumped: keepalives flow, so the link survives well past the 5s timeout.
    for (int i = 0; i < 30; ++i) { pump_both(); }   // 15s of logical time
    CHECK(server.client_count() == 1);
    CHECK(client.is_alive());

    // Client goes silent: the server hears nothing and drops it after the timeout.
    for (int i = 0; i < 40 && server.client_count() > 0; ++i) {
        server.update(0.5f);
        drain(server);
    }
    CHECK(server.client_count() == 0);

    server.disconnect();
    client.disconnect();
}
#endif
