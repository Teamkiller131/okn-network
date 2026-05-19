#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <memory>

namespace okn::network {

class UdpSocket {
public:
    explicit UdpSocket(AsioAdapter& adapter);
    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;
    ~UdpSocket();

    auto bind(Port port) -> bool;
    auto send_to(const void* data, usize size, const NetAddress& addr) -> usize;
    auto recv_from(void* buffer, usize size, NetAddress& addr) -> usize;
    auto is_bound() const -> bool;
    auto local_port() const -> Port;
    void close();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::network
