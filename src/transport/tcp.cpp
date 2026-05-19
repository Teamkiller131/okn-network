#include <okn/network/transport/tcp.hpp>
#include <okn/network/transport/asio_adapter.hpp>

namespace okn::network {

namespace {

asio::ip::tcp::endpoint to_tcp_endpoint(const NetAddress& addr)
{
    return {asio::ip::address_v4(addr.ip), addr.port};
}

NetAddress from_tcp_endpoint(const asio::ip::tcp::endpoint& ep)
{
    return {ep.address().to_v4().to_uint(), ep.port()};
}

} // namespace

TcpStream::TcpStream(AsioAdapter& adapter)
    : socket_(adapter.get_context())
{
}

TcpStream::TcpStream(AsioAdapter& /*adapter*/, asio::ip::tcp::socket socket)
    : socket_(std::move(socket))
{
    connected_ = socket_.is_open();
}

TcpStream::~TcpStream()
{
    close();
}

auto TcpStream::connect(const NetAddress& addr) -> bool
{
    asio::error_code ec;
    socket_.connect(to_tcp_endpoint(addr), ec);
    if (!ec) {
        connected_ = true;
        return true;
    }
    return false;
}

auto TcpStream::send(const void* data, usize size) -> usize
{
    if (!connected_) {
        return 0;
    }

    asio::error_code ec;
    auto written = socket_.write_some(asio::buffer(data, size), ec);
    if (ec) {
        connected_ = false;
        return 0;
    }
    return static_cast<usize>(written);
}

auto TcpStream::recv(void* buffer, usize size) -> usize
{
    if (!connected_) {
        return 0;
    }

    asio::error_code ec;
    auto read = socket_.read_some(asio::buffer(buffer, size), ec);
    if (ec) {
        if (ec == asio::error::eof) {
            connected_ = false;
        }
        return 0;
    }
    return static_cast<usize>(read);
}

auto TcpStream::is_connected() const -> bool
{
    return connected_ && socket_.is_open();
}

void TcpStream::close()
{
    if (socket_.is_open()) {
        asio::error_code ec;
        socket_.shutdown(asio::ip::tcp::socket::shutdown_both, ec);
        socket_.close(ec);
    }
    connected_ = false;
}

auto TcpStream::remote_address() const -> NetAddress
{
    asio::error_code ec;
    auto ep = socket_.remote_endpoint(ec);
    if (ec) {
        return {};
    }
    return from_tcp_endpoint(ep);
}

auto TcpStream::native_socket() -> asio::ip::tcp::socket&
{
    return socket_;
}

auto TcpStream::native_socket() const -> const asio::ip::tcp::socket&
{
    return socket_;
}

TcpAcceptor::TcpAcceptor(AsioAdapter& adapter)
    : adapter_(adapter)
    , acceptor_(adapter.get_context())
{
}

TcpAcceptor::~TcpAcceptor()
{
    close();
}

auto TcpAcceptor::listen(Port port) -> bool
{
    asio::error_code ec;
    acceptor_.open(asio::ip::tcp::v4(), ec);
    if (ec) {
        return false;
    }

    acceptor_.set_option(asio::ip::tcp::acceptor::reuse_address(true), ec);

    acceptor_.bind(asio::ip::tcp::endpoint(asio::ip::tcp::v4(), port), ec);
    if (ec) {
        return false;
    }

    acceptor_.listen(asio::socket_base::max_listen_connections, ec);
    if (ec) {
        return false;
    }

    port_ = acceptor_.local_endpoint().port();
    return true;
}

auto TcpAcceptor::accept() -> std::unique_ptr<TcpStream>
{
    asio::error_code ec;
    auto sock = acceptor_.accept(ec);
    if (ec) {
        return nullptr;
    }
    return std::make_unique<TcpStream>(adapter_, std::move(sock));
}

auto TcpAcceptor::local_port() const -> Port
{
    return port_;
}

void TcpAcceptor::close()
{
    if (acceptor_.is_open()) {
        asio::error_code ec;
        acceptor_.close(ec);
    }
    port_ = 0;
}

} // namespace okn::network
