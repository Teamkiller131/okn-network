#pragma once

#include <okn/network/network_types.hpp>
#include <okn/network/transport/asio_adapter.hpp>
#include <memory>

namespace okn::network {

class TcpStream : public ITransport {
public:
    explicit TcpStream(AsioAdapter& adapter);
    TcpStream(const TcpStream&) = delete;
    TcpStream& operator=(const TcpStream&) = delete;
    ~TcpStream() override;

    auto connect(const NetAddress& addr) -> bool;
    auto send(const void* data, usize size) -> usize override;
    auto recv(void* buffer, usize size) -> usize override;
    auto is_connected() const -> bool override;
    auto remote_address() const -> NetAddress;
    void close() override;

    // Put the socket in non-blocking mode so recv() returns 0 immediately instead
    // of blocking when no data is available — required to poll a connection from a
    // single-threaded server/client update loop.
    void set_non_blocking(bool enabled);

private:
    friend class TcpAcceptor;  // accept() adopts a freshly-accepted socket into impl_
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class TcpAcceptor {
public:
    explicit TcpAcceptor(AsioAdapter& adapter);
    TcpAcceptor(const TcpAcceptor&) = delete;
    TcpAcceptor& operator=(const TcpAcceptor&) = delete;
    ~TcpAcceptor();

    auto listen(Port port) -> bool;
    auto accept() -> std::unique_ptr<TcpStream>;
    // Non-blocking accept: returns the next pending connection, or nullptr if none
    // is waiting — so a server can poll for new clients from its update loop. The
    // returned stream is itself non-blocking.
    auto try_accept() -> std::unique_ptr<TcpStream>;
    auto local_port() const -> Port;
    void close();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::network
