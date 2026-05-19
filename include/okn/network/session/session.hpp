#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/transport.hpp>
#include <okn/network/reliability/reliability_layer.hpp>
#include <okn/network/heartbeat/heartbeat.hpp>
#include <okn/network/reconnect/reconnect.hpp>
#include <memory>
#include <vector>

namespace okn::network {

class Session {
public:
    Session();

    auto create_server(Port port) -> bool;
    auto connect_to(const NetAddress& addr) -> bool;
    void disconnect();
    void update(f32 delta_time);

    auto send(const void* data, usize size, bool reliable = true) -> bool;
    auto recv(void* buffer, usize size) -> bool;

    auto client_count() const -> usize;
    auto is_server() const -> bool { return is_server_; }

private:
    bool is_server_ = false;
    std::shared_ptr<AsioAdapter> adapter_;
    std::unique_ptr<TcpAcceptor> acceptor_;
    std::unique_ptr<TcpTransport> transport_;
    std::unique_ptr<ReliabilityLayer> reliability_;
    std::unique_ptr<Heartbeat> heartbeat_;
    std::unique_ptr<ReconnectManager> reconnect_;
    std::vector<std::unique_ptr<TcpTransport>> clients_;
};

} // namespace okn::network
