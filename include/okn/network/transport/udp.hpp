#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <asio.hpp>
#include <memory>

namespace okn::network {

class UdpSocket {
public:
    explicit UdpSocket(AsioAdapter& adapter);
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;

    auto bind(Port port) -> bool;
    auto send_to(const void* data, usize size, const NetAddress& addr) -> usize;
    auto recv_from(void* buffer, usize size, NetAddress& addr) -> usize;
    auto is_bound() const -> bool;
    auto local_port() const -> Port;
    auto native_socket() -> asio::ip::udp::socket&;
    auto native_socket() const -> const asio::ip::udp::socket&;
    void close();

private:
    asio::ip::udp::socket socket_;
    bool bound_ = false;
    Port port_ = 0;
};

} // namespace okn::network
