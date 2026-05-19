#include <doctest/doctest.h>
#include <okn/network/mux/mux.hpp>
#include <okn/network/network_types.hpp>
#include <cstring>

using namespace okn::network;

namespace {

class MockTransport : public ITransport {
public:
    MockTransport() = default;

    auto send(const void* data, usize size) -> usize override
    {
        send_buf.assign(static_cast<const u8*>(data),
                        static_cast<const u8*>(data) + size);
        return size;
    }

    auto recv(void* buffer, usize size) -> usize override
    {
        if (recv_buf.empty()) return 0;
        usize to_copy = std::min(size, recv_buf.size());
        std::memcpy(buffer, recv_buf.data(), to_copy);
        recv_buf.erase(recv_buf.begin(),
                       recv_buf.begin() + static_cast<std::ptrdiff_t>(to_copy));
        return to_copy;
    }

    auto is_connected() const -> bool override { return true; }
    void close() override {}

    void queue_recv(const void* data, usize size)
    {
        const auto* src = static_cast<const u8*>(data);
        recv_buf.insert(recv_buf.end(), src, src + size);
    }

    std::vector<u8> send_buf;
    std::vector<u8> recv_buf;
};

} // namespace

TEST_CASE("okn::network::ConnectionMux - default construction")
{
    ConnectionMux mux;
    CHECK(mux.channel_count() == 0);
}

TEST_CASE("okn::network::ConnectionMux - construction with transport")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    CHECK(mux.channel_count() == 0);
}

TEST_CASE("okn::network::ConnectionMux - create channel")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{1};
    CHECK(mux.create_channel(id));
    CHECK(mux.channel_count() == 1);
}

TEST_CASE("okn::network::ConnectionMux - create duplicate channel fails")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{42};
    CHECK(mux.create_channel(id));
    CHECK_FALSE(mux.create_channel(id));
    CHECK(mux.channel_count() == 1);
}

TEST_CASE("okn::network::ConnectionMux - create multiple channels")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    CHECK(mux.create_channel({1}));
    CHECK(mux.create_channel({2}));
    CHECK(mux.create_channel({3}));
    CHECK(mux.channel_count() == 3);
}

TEST_CASE("okn::network::ConnectionMux - close channel")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{10};
    mux.create_channel(id);
    mux.close_channel(id);
    CHECK(mux.channel_count() == 0);
}

TEST_CASE("okn::network::ConnectionMux - send on channel")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{5};
    mux.create_channel(id);

    u8 payload[] = {10, 20, 30, 40};
    auto sent = mux.send_channel(id, payload, 4);
    CHECK(sent > 0);
}

TEST_CASE("okn::network::ConnectionMux - send on non-existent channel returns 0")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    u8 data[] = {1, 2, 3};
    auto sent = mux.send_channel({99}, data, 3);
    CHECK(sent == 0);
}

TEST_CASE("okn::network::ConnectionMux - recv on empty channel returns 0")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{7};
    mux.create_channel(id);

    u8 buf[256] = {};
    auto recvd = mux.recv_channel(id, buf, sizeof(buf));
    CHECK(recvd == 0);
}

TEST_CASE("okn::network::ConnectionMux - update routes incoming data to channel")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{3};
    mux.create_channel(id);

    u8 payload[] = {5, 6, 7, 8};
    u32 ch_id = 3;
    std::vector<u8> framed;
    framed.insert(framed.end(),
                  reinterpret_cast<const u8*>(&ch_id),
                  reinterpret_cast<const u8*>(&ch_id) + sizeof(u32));
    framed.insert(framed.end(), payload, payload + 4);

    transport.queue_recv(framed.data(), framed.size());
    mux.update();

    u8 buf[256] = {};
    auto recvd = mux.recv_channel(id, buf, sizeof(buf));
    CHECK(recvd == 4);
    CHECK(buf[0] == 5);
    CHECK(buf[3] == 8);
}

TEST_CASE("okn::network::ConnectionMux - close channel then recv returns 0")
{
    MockTransport transport;
    ConnectionMux mux(transport);
    ConnectionMux::ChannelId id{2};
    mux.create_channel(id);
    mux.close_channel(id);

    u8 buf[256] = {};
    auto recvd = mux.recv_channel(id, buf, sizeof(buf));
    CHECK(recvd == 0);
}

TEST_CASE("okn::network::ConnectionMux - bind transport after construction")
{
    MockTransport transport;
    ConnectionMux mux;
    mux.bind(transport);
    CHECK(mux.create_channel({1}));
    CHECK(mux.channel_count() == 1);
}

TEST_CASE("okn::network::ConnectionMux - ChannelId equality")
{
    ConnectionMux::ChannelId a{5};
    ConnectionMux::ChannelId b{5};
    ConnectionMux::ChannelId c{6};
    CHECK(a == b);
    CHECK_FALSE(a == c);
}

TEST_CASE("okn::network::ConnectionMux - send without transport returns 0")
{
    ConnectionMux mux;
    mux.create_channel({1});
    u8 data[] = {1};
    auto sent = mux.send_channel({1}, data, 1);
    CHECK(sent == 0);
}
