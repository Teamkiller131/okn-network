#ifdef OKN_NET_HAS_ASIO

#include <okn/network/transport/tcp.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <asio.hpp>

namespace okn::network {

struct TcpStream::Impl {
    asio::ip::tcp::socket socket;
    bool connected = false;
    Impl(asio::io_context& ctx) : socket(ctx) {}
};

TcpStream::TcpStream(AsioAdapter& adapter)
    : impl_(std::make_unique<Impl>(*static_cast<asio::io_context*>(adapter.native_context()))) {}
TcpStream::~TcpStream() { close(); }

auto TcpStream::connect(const NetAddress& addr) -> bool {
    asio::error_code ec;
    impl_->socket.connect(asio::ip::tcp::endpoint(asio::ip::address_v4(addr.ip), addr.port), ec);
    impl_->connected = !ec;
    return !ec;
}

auto TcpStream::send(const void* data, usize size) -> usize {
    if (!impl_->connected) return 0;
    asio::error_code ec;
    auto n = impl_->socket.write_some(asio::buffer(data, size), ec);
    return ec ? 0 : static_cast<usize>(n);
}

auto TcpStream::recv(void* buffer, usize size) -> usize {
    if (!impl_->connected) return 0;
    asio::error_code ec;
    auto n = impl_->socket.read_some(asio::buffer(buffer, size), ec);
    return ec ? 0 : static_cast<usize>(n);
}

auto TcpStream::is_connected() const -> bool { return impl_->connected; }
void TcpStream::close() {
    if (impl_->socket.is_open()) {
        asio::error_code ec;
        impl_->socket.close(ec);
    }
    impl_->connected = false;
}
auto TcpStream::remote_address() const -> NetAddress { return {}; }
void TcpStream::set_non_blocking(bool enabled) {
    asio::error_code ec;
    impl_->socket.non_blocking(enabled, ec);
}

struct TcpAcceptor::Impl {
    AsioAdapter& adapter;
    std::unique_ptr<asio::ip::tcp::acceptor> acceptor;
    Port port = 0;
    Impl(AsioAdapter& a) : adapter(a) {}
};

TcpAcceptor::TcpAcceptor(AsioAdapter& adapter) : impl_(std::make_unique<Impl>(adapter)) {}
TcpAcceptor::~TcpAcceptor() { close(); }

auto TcpAcceptor::listen(Port port) -> bool {
    auto* ctx = static_cast<asio::io_context*>(impl_->adapter.native_context());
    if (ctx == nullptr) { return false; }

    asio::error_code ec;
    impl_->acceptor = std::make_unique<asio::ip::tcp::acceptor>(*ctx);
    impl_->acceptor->open(asio::ip::tcp::v4(), ec);
    if (ec) { return false; }
    impl_->acceptor->set_option(asio::socket_base::reuse_address(true), ec);
    impl_->acceptor->bind(asio::ip::tcp::endpoint(asio::ip::tcp::v4(), port), ec);
    if (ec) { return false; }
    impl_->acceptor->listen(asio::socket_base::max_listen_connections, ec);
    if (ec) { return false; }
    impl_->port = impl_->acceptor->local_endpoint(ec).port();  // actual (ephemeral) port
    return true;
}

auto TcpAcceptor::accept() -> std::unique_ptr<TcpStream> {
    if (!impl_->acceptor || !impl_->acceptor->is_open()) { return nullptr; }
    auto* ctx = static_cast<asio::io_context*>(impl_->adapter.native_context());
    if (ctx == nullptr) { return nullptr; }

    asio::error_code ec;
    impl_->acceptor->non_blocking(false, ec);   // honor the blocking contract even after try_accept()
    asio::ip::tcp::socket sock(*ctx);
    impl_->acceptor->accept(sock, ec);  // blocking; returns a connection from the backlog
    if (ec) { return nullptr; }

    auto stream = std::make_unique<TcpStream>(impl_->adapter);
    stream->impl_->socket = std::move(sock);  // adopt the accepted socket (friend access)
    stream->impl_->connected = true;
    return stream;
}

auto TcpAcceptor::try_accept() -> std::unique_ptr<TcpStream> {
    if (!impl_->acceptor || !impl_->acceptor->is_open()) { return nullptr; }
    auto* ctx = static_cast<asio::io_context*>(impl_->adapter.native_context());
    if (ctx == nullptr) { return nullptr; }

    asio::error_code ec;
    impl_->acceptor->non_blocking(true, ec);   // poll, don't block
    asio::ip::tcp::socket sock(*ctx);
    impl_->acceptor->accept(sock, ec);         // returns would_block when none pending
    if (ec) { return nullptr; }

    sock.non_blocking(true, ec);               // accepted socket must be pollable too
    if (ec) { return nullptr; }                // don't hand back a blocking stream (would hang the poll loop)
    auto stream = std::make_unique<TcpStream>(impl_->adapter);
    stream->impl_->socket = std::move(sock);   // adopt (friend access)
    stream->impl_->connected = true;
    return stream;
}

auto TcpAcceptor::local_port() const -> Port { return impl_->port; }

void TcpAcceptor::close() {
    if (impl_->acceptor && impl_->acceptor->is_open()) {
        asio::error_code ec;
        impl_->acceptor->close(ec);
    }
}

} // namespace okn::network

#else

#include <okn/network/transport/tcp.hpp>
#include <okn/network/transport/asio_adapter.hpp>

namespace okn::network {

struct TcpStream::Impl { bool connected = false; };
TcpStream::TcpStream(AsioAdapter&) : impl_(std::make_unique<Impl>()) {}
TcpStream::~TcpStream() = default;
auto TcpStream::connect(const NetAddress&) -> bool { return false; }
auto TcpStream::send(const void*, usize) -> usize { return 0; }
auto TcpStream::recv(void*, usize) -> usize { return 0; }
auto TcpStream::is_connected() const -> bool { return false; }
void TcpStream::close() {}
auto TcpStream::remote_address() const -> NetAddress { return {}; }
void TcpStream::set_non_blocking(bool) {}

struct TcpAcceptor::Impl { Port port = 0; };
TcpAcceptor::TcpAcceptor(AsioAdapter&) : impl_(std::make_unique<Impl>()) {}
TcpAcceptor::~TcpAcceptor() = default;
auto TcpAcceptor::listen(Port) -> bool { return false; }
auto TcpAcceptor::accept() -> std::unique_ptr<TcpStream> { return nullptr; }
auto TcpAcceptor::try_accept() -> std::unique_ptr<TcpStream> { return nullptr; }
auto TcpAcceptor::local_port() const -> Port { return impl_->port; }
void TcpAcceptor::close() {}

} // namespace okn::network

#endif