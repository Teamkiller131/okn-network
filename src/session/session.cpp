#ifdef OKN_NET_HAS_ASIO
#include <okn/network/session/session.hpp>
#include <algorithm>

namespace okn::network {

namespace {
constexpr f32 kKeepaliveInterval = 1.0f;   // seconds between keepalive probes
constexpr f32 kLivenessTimeout = 5.0f;     // drop / mark-dead a peer silent this long
}

Session::Session()
    : adapter_(std::make_shared<AsioAdapter>())
{
    adapter_->run();
}

auto Session::create_server(Port port) -> bool
{
    is_server_ = true;
    acceptor_ = std::make_unique<TcpAcceptor>(*adapter_);
    return acceptor_->listen(port);     // actually bind + listen on the port
}

auto Session::connect_to(const NetAddress& addr) -> bool
{
    is_server_ = false;

    auto stream = std::make_unique<TcpStream>(*adapter_);
    if (!stream->connect(addr)) {
        return false;
    }
    stream->set_non_blocking(true);     // poll recv without blocking the update loop

    transport_ = std::make_unique<TcpTransport>(adapter_, std::move(stream));
    reliability_ = std::make_unique<ReliabilityLayer>(*transport_);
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
    reconnect_.reset();
    transport_.reset();
    acceptor_.reset();
    keepalive_timer_ = 0.0f;
    if (adapter_) {
        adapter_->stop();
    }
    is_server_ = false;
}

void Session::update(f32 delta_time)
{
    // Server: pick up any newly connected clients (each gets its own persistent
    // reliability layer so sequence/ack state survives across frames), then tick.
    if (is_server_ && acceptor_) {
        while (auto stream = acceptor_->try_accept()) {
            ServerClient sc;
            sc.transport = std::make_unique<TcpTransport>(adapter_, std::move(stream));
            sc.reliability = std::make_unique<ReliabilityLayer>(*sc.transport);
            clients_.push_back(std::move(sc));
        }
        for (auto& c : clients_) {
            c.reliability->update(delta_time);
        }
    }

    if (reliability_) reliability_->update(delta_time);
    if (reconnect_)   reconnect_->update(delta_time);

    // Periodic keepalives so an idle connection still proves liveness both ways.
    keepalive_timer_ += delta_time;
    if (keepalive_timer_ >= kKeepaliveInterval) {
        keepalive_timer_ = 0.0f;
        if (reliability_) reliability_->send_keepalive();
        for (auto& c : clients_) { c.reliability->send_keepalive(); }
    }

    // Server: drop any client that has gone silent past the liveness timeout.
    if (is_server_) {
        clients_.erase(
            std::remove_if(clients_.begin(), clients_.end(),
                [](const ServerClient& c) {
                    return c.reliability->time_since_last_recv() > kLivenessTimeout;
                }),
            clients_.end());
    }
}

auto Session::send(const void* data, usize size, bool reliable) -> bool
{
    if (is_server_) {
        if (clients_.empty()) return false;
        for (auto& c : clients_) {
            c.reliability->send(data, size, reliable);   // broadcast to every client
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
    if (is_server_) {
        for (auto& c : clients_) {
            u32 seq = 0;
            if (c.reliability->recv(buffer, size, seq)) {
                return true;
            }
        }
        return false;
    }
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

auto Session::local_port() const -> Port
{
    return acceptor_ ? acceptor_->local_port() : 0;
}

auto Session::is_alive() const -> bool
{
    if (is_server_) {
        return !clients_.empty();   // alive while at least one client is still connected
    }
    return reliability_ && reliability_->time_since_last_recv() <= kLivenessTimeout;
}

} // namespace okn::network

#endif
