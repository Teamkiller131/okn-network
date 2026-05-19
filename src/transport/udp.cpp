#include <okn/network/transport/udp.hpp>
#include <okn/network/transport/asio_adapter.hpp>

namespace okn::network {

namespace {

asio::ip::udp::endpoint to_udp_endpoint(const NetAddress& addr)
{
    return {asio::ip::address_v4(addr.ip), addr.port};
}

NetAddress from_udp_endpoint(const asio::ip::udp::endpoint& ep)
{
    return {ep.address().to_v4().to_uint(), ep.port()};
}

} // namespace

UdpSocket::UdpSocket(AsioAdapter& adapter)
    : socket_(adapter.get_context())
{
}

UdpSocket::~UdpSocket()
{
    close();
}

auto UdpSocket::bind(Port port) -> bool
{
    asio::error_code ec;
    socket_.open(asio::ip::udp::v4(), ec);
    if (ec) {
        return false;
    }

    socket_.bind(asio::ip::udp::endpoint(asio::ip::udp::v4(), port), ec);
    if (ec) {
        return false;
    }

    bound_ = true;
    port_ = socket_.local_endpoint().port();
    return true;
}

auto UdpSocket::send_to(const void* data, usize size, const NetAddress& addr) -> usize
{
    if (!bound_) {
        return 0;
    }

    asio::error_code ec;
    auto sent = socket_.send_to(asio::buffer(data, size), to_udp_endpoint(addr), 0, ec);
    if (ec) {
        return 0;
    }
    return static_cast<usize>(sent);
}

auto UdpSocket::recv_from(void* buffer, usize size, NetAddress& addr) -> usize
{
    if (!bound_) {
        return 0;
    }

    asio::error_code ec;
    asio::ip::udp::endpoint sender;
    auto received = socket_.receive_from(asio::buffer(buffer, size), sender, 0, ec);
    if (ec) {
        return 0;
    }
    addr = from_udp_endpoint(sender);
    return static_cast<usize>(received);
}

auto UdpSocket::is_bound() const -> bool
{
    return bound_ && socket_.is_open();
}

auto UdpSocket::local_port() const -> Port
{
    return port_;
}

void UdpSocket::close()
{
    if (socket_.is_open()) {
        asio::error_code ec;
        socket_.close(ec);
    }
    bound_ = false;
    port_ = 0;
}

auto UdpSocket::native_socket() -> asio::ip::udp::socket&
{
    return socket_;
}

auto UdpSocket::native_socket() const -> const asio::ip::udp::socket&
{
    return socket_;
}

} // namespace okn::network
