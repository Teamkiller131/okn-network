#ifdef OKN_NET_HAS_ASIO
#include <okn/network/session/session.hpp>
#include <algorithm>

namespace okn::network {

Session::Session()
    : adapter_(std::make_shared<AsioAdapter>())
{
    adapter_->run();
}

auto Session::create_server(Port /*port*/) -> bool
{
    is_server_ = true;
    acceptor_ = std::make_unique<TcpAcceptor>(*adapter_);
    return true;
}

auto Session::connect_to(const NetAddress& addr) -> bool
{
    is_server_ = false;

    auto stream = std::make_unique<TcpStream>(*adapter_);
    if (!stream->connect(addr)) {
        return false;
    }

    transport_ = std::make_unique<TcpTransport>(adapter_, std::move(stream));
    reliability_ = std::make_unique<ReliabilityLayer>(*transport_);
    heartbeat_ = std::make_unique<Heartbeat>(*transport_);
    reconnect_ = std::make_unique<ReconnectManager>(*transport_);

    return reconnect_->connect(addr);
}

void Session::disconnect()
{
    if (reconnect_) {
        reconnect_->disconnect();
    }
    clients_.clear();
    reliability_.reset();
    heartbeat_.reset();
    reconnect_.reset();
    transport_.reset();
    acceptor_.reset();
    if (adapter_) {
        adapter_->stop();
    }
    is_server_ = false;
}

void Session::update(f32 delta_time)
{
    if (reliability_) {
        reliability_->update(delta_time);
    }
    if (heartbeat_) {
        heartbeat_->update(delta_time);
    }
    if (reconnect_) {
        reconnect_->update(delta_time);
    }
}

auto Session::send(const void* data, usize size, bool reliable) -> bool
{
    if (is_server_ && !clients_.empty()) {
        for (auto& client : clients_) {
            ReliabilityLayer temp_rl(*client);
            temp_rl.send(data, size, reliable);
        }
        return true;
    }

    if (reliability_) {
        reliability_->send(data, size, reliable);
        return true;
    }

    return false;
}

auto Session::recv(void* buffer, usize size) -> bool
{
    if (reliability_) {
        u32 seq = 0;
        return reliability_->recv(buffer, size, seq);
    }
    return false;
}

auto Session::client_count() const -> usize
{
    return clients_.size();
}

} // namespace okn::network

#endif