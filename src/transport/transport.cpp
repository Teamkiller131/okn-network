#ifdef OKN_NET_HAS_ASIO
#include <okn/network/transport/transport.hpp>

namespace okn::network {

TcpTransport::TcpTransport(std::shared_ptr<AsioAdapter> adapter, std::unique_ptr<TcpStream> stream)
    : adapter_(std::move(adapter))
    , stream_(std::move(stream))
{
}

TcpTransport::~TcpTransport()
{
    close();
}

auto TcpTransport::send(const void* data, usize size) -> usize
{
    if (!stream_) {
        return 0;
    }
    return stream_->send(data, size);
}

auto TcpTransport::recv(void* buffer, usize size) -> usize
{
    if (!stream_) {
        return 0;
    }
    return stream_->recv(buffer, size);
}

auto TcpTransport::is_connected() const -> bool
{
    if (!stream_) {
        return false;
    }
    return stream_->is_connected();
}

void TcpTransport::close()
{
    if (stream_) {
        stream_->close();
    }
}

UdpTransport::UdpTransport(std::shared_ptr<AsioAdapter> adapter, std::unique_ptr<UdpSocket> socket,
                           const NetAddress& remote)
    : adapter_(std::move(adapter))
    , socket_(std::move(socket))
    , remote_(remote)
{
}

UdpTransport::~UdpTransport()
{
    close();
}

auto UdpTransport::send(const void* data, usize size) -> usize
{
    if (!socket_) {
        return 0;
    }
    return socket_->send_to(data, size, remote_);
}

auto UdpTransport::recv(void* buffer, usize size) -> usize
{
    if (!socket_) {
        return 0;
    }
    return socket_->recv_from(buffer, size, remote_);
}

auto UdpTransport::is_connected() const -> bool
{
    if (!socket_) {
        return false;
    }
    return socket_->is_bound();
}

void UdpTransport::close()
{
    if (socket_) {
        socket_->close();
    }
}

void UdpTransport::set_remote(const NetAddress& addr)
{
    remote_ = addr;
}

} // namespace okn::network

#endif