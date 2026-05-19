#ifdef OKN_NET_HAS_ASIO
#include <okn/network/transport/loopback_test.hpp>

namespace okn::network {

auto create_loopback_pair() -> std::pair<std::unique_ptr<ITransport>, std::unique_ptr<ITransport>>
{
    auto adapter = std::make_shared<AsioAdapter>();
    adapter->run();

    NetAddress localhost{};
    localhost.ip = 0x7f000001;

    TcpAcceptor acceptor(*adapter);
    if (!acceptor.listen(0)) {
        adapter->stop();
        return {};
    }

    localhost.port = acceptor.local_port();

    auto client_stream = std::make_unique<TcpStream>(*adapter);
    if (!client_stream->connect(localhost)) {
        adapter->stop();
        return {};
    }

    auto server_stream = acceptor.accept();
    if (!server_stream) {
        adapter->stop();
        return {};
    }

    acceptor.close();

    auto server = std::make_unique<TcpTransport>(adapter, std::move(server_stream));
    auto client = std::make_unique<TcpTransport>(adapter, std::move(client_stream));

    return {std::move(server), std::move(client)};
}

} // namespace okn::network

#endif