#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <asio.hpp>
#include <memory>

namespace okn::network {

class TcpStream : public ITransport {
public:
    explicit TcpStream(AsioAdapter& adapter);
    TcpStream(AsioAdapter& adapter, asio::ip::tcp::socket socket);
    ~TcpStream();

    TcpStream(const TcpStream&) = delete;
    TcpStream& operator=(const TcpStream&) = delete;

    auto connect(const NetAddress& addr) -> bool;
    auto send(const void* data, usize size) -> usize override;
    auto recv(void* buffer, usize size) -> usize override;
    auto is_connected() const -> bool override;
    auto remote_address() const -> NetAddress;
    auto native_socket() -> asio::ip::tcp::socket&;
    auto native_socket() const -> const asio::ip::tcp::socket&;
    void close() override;

private:
    asio::ip::tcp::socket socket_;
    bool connected_ = false;
};

class TcpAcceptor {
public:
    explicit TcpAcceptor(AsioAdapter& adapter);
    ~TcpAcceptor();

    TcpAcceptor(const TcpAcceptor&) = delete;
    TcpAcceptor& operator=(const TcpAcceptor&) = delete;

    auto listen(Port port) -> bool;
    auto accept() -> std::unique_ptr<TcpStream>;
    auto local_port() const -> Port;
    void close();

private:
    AsioAdapter& adapter_;
    asio::ip::tcp::acceptor acceptor_;
    Port port_ = 0;
};

} // namespace okn::network
