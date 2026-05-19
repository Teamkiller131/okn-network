#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/tcp.hpp>
#include <okn/network/transport/udp.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <memory>

namespace okn::network {

class TcpTransport final : public ITransport {
public:
    TcpTransport(std::shared_ptr<AsioAdapter> adapter, std::unique_ptr<TcpStream> stream);
    ~TcpTransport() override;

    TcpTransport(const TcpTransport&) = delete;
    TcpTransport& operator=(const TcpTransport&) = delete;

    auto send(const void* data, usize size) -> usize override;
    auto recv(void* buffer, usize size) -> usize override;
    auto is_connected() const -> bool override;
    void close() override;

private:
    std::shared_ptr<AsioAdapter> adapter_;
    std::unique_ptr<TcpStream> stream_;
};

class UdpTransport final : public ITransport {
public:
    UdpTransport(std::shared_ptr<AsioAdapter> adapter, std::unique_ptr<UdpSocket> socket, const NetAddress& remote);
    ~UdpTransport() override;

    UdpTransport(const UdpTransport&) = delete;
    UdpTransport& operator=(const UdpTransport&) = delete;

    auto send(const void* data, usize size) -> usize override;
    auto recv(void* buffer, usize size) -> usize override;
    auto is_connected() const -> bool override;
    void close() override;
    void set_remote(const NetAddress& addr);

private:
    std::shared_ptr<AsioAdapter> adapter_;
    std::unique_ptr<UdpSocket> socket_;
    NetAddress remote_;
};

} // namespace okn::network
