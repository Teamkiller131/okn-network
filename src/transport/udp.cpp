#ifdef OKN_NET_HAS_ASIO

#include <okn/network/transport/udp.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <asio.hpp>

namespace okn::network {

struct UdpSocket::Impl {
    asio::ip::udp::socket socket;
    bool bound = false;
    Port port = 0;
    Impl(asio::io_context& ctx) : socket(ctx) {}
};

UdpSocket::UdpSocket(AsioAdapter& adapter)
    : impl_(std::make_unique<Impl>(*static_cast<asio::io_context*>(adapter.native_context()))) {}
UdpSocket::~UdpSocket() = default;

auto UdpSocket::bind(Port port) -> bool {
    asio::error_code ec;
    impl_->socket.open(asio::ip::udp::v4(), ec);
    if (ec) return false;
    impl_->socket.bind(asio::ip::udp::endpoint(asio::ip::udp::v4(), port), ec);
    if (ec) return false;
    impl_->bound = true;
    // Record the *actual* bound port so bind(0) (OS-assigned ephemeral) is usable.
    impl_->port = impl_->socket.local_endpoint(ec).port();
    return true;
}

auto UdpSocket::send_to(const void* data, usize size, const NetAddress& addr) -> usize {
    if (!impl_->bound) return 0;
    asio::error_code ec;
    auto n = impl_->socket.send_to(asio::buffer(data, size),
        asio::ip::udp::endpoint(asio::ip::address_v4(addr.ip), addr.port), 0, ec);
    return ec ? 0 : static_cast<usize>(n);
}

auto UdpSocket::recv_from(void* buffer, usize size, NetAddress& addr) -> usize {
    if (!impl_->bound) return 0;
    asio::error_code ec;
    asio::ip::udp::endpoint sender;
    auto n = impl_->socket.receive_from(asio::buffer(buffer, size), sender, 0, ec);
    if (ec) return 0;
    addr.ip = sender.address().to_v4().to_uint();
    addr.port = sender.port();
    return static_cast<usize>(n);
}

auto UdpSocket::is_bound() const -> bool { return impl_->bound; }
auto UdpSocket::local_port() const -> Port { return impl_->port; }
void UdpSocket::close() {
    if (impl_->socket.is_open()) {
        asio::error_code ec;
        impl_->socket.close(ec);
    }
    impl_->bound = false;
}

} // namespace okn::network

#else

#include <okn/network/transport/udp.hpp>
#include <okn/network/transport/asio_adapter.hpp>

namespace okn::network {

struct UdpSocket::Impl { bool bound = false; Port port = 0; };
UdpSocket::UdpSocket(AsioAdapter&) : impl_(std::make_unique<Impl>()) {}
UdpSocket::~UdpSocket() = default;
auto UdpSocket::bind(Port) -> bool { return false; }
auto UdpSocket::send_to(const void*, usize, const NetAddress&) -> usize { return 0; }
auto UdpSocket::recv_from(void*, usize, NetAddress&) -> usize { return 0; }
auto UdpSocket::is_bound() const -> bool { return false; }
auto UdpSocket::local_port() const -> Port { return 0; }
void UdpSocket::close() {}

} // namespace okn::network

#endif