#include <doctest/doctest.h>
#include <okn/network/network_types.hpp>
#include <okn/network/session/session.hpp>

TEST_CASE("okn::network::Session - default construction")
{
    okn::network::Session session;
    CHECK_FALSE(session.is_server());
    CHECK(session.client_count() == 0);
}

TEST_CASE("okn::network::Session - create_server")
{
    okn::network::Session session;
    const bool ok = session.create_server(8080);
    CHECK(ok);
    CHECK(session.is_server());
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
