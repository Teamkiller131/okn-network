#include <okn/network/mux/mux.hpp>
#include <okn/network/transport/transport.hpp>
#include <cstring>
#include <algorithm>

namespace okn::network {

ConnectionMux::ConnectionMux() = default;

ConnectionMux::ConnectionMux(ITransport& transport)
    : transport_(&transport)
{
}

ConnectionMux::~ConnectionMux() = default;

auto ConnectionMux::bind(ITransport& transport) -> void
{
    transport_ = &transport;
}

auto ConnectionMux::create_channel(ChannelId id, const ChannelConfig& cfg) -> bool
{
    for (auto& ch : channels_) {
        if (ch.id == id) {
            return false;
        }
    }

    Channel ch{};
    ch.id = id;
    ch.cfg = cfg;
    ch.recv_buffer.reserve(cfg.max_buffer);
    channels_.push_back(std::move(ch));
    return true;
}

auto ConnectionMux::close_channel(ChannelId id) -> void
{
    auto it = std::find_if(channels_.begin(), channels_.end(),
                           [id](const Channel& ch) { return ch.id == id; });
    if (it != channels_.end()) {
        it->active = false;
        channels_.erase(it);
    }
}

auto ConnectionMux::send_channel(ChannelId id, const void* data, usize size) -> usize
{
    if (!transport_) return 0;

    auto it = std::find_if(channels_.begin(), channels_.end(),
                           [id](const Channel& ch) { return ch.id == id && ch.active; });
    if (it == channels_.end()) return 0;

    const usize header_size = sizeof(u32);
    const usize total = header_size + size;

    if (scratch_.size() < total) {
        scratch_.resize(total);
    }

    u32 ch_id = id.value;
    std::memcpy(scratch_.data(), &ch_id, sizeof(u32));
    if (size > 0 && data != nullptr) {
        std::memcpy(scratch_.data() + header_size, data, size);
    }

    return transport_->send(scratch_.data(), total);
}

auto ConnectionMux::recv_channel(ChannelId id, void* buffer, usize size) -> usize
{
    auto it = std::find_if(channels_.begin(), channels_.end(),
                           [id](const Channel& ch) { return ch.id == id && ch.active; });
    if (it == channels_.end()) return 0;

    usize available = it->recv_buffer.size();
    if (available == 0) return 0;

    usize to_copy = std::min(size, available);
    std::memcpy(buffer, it->recv_buffer.data(), to_copy);
    it->recv_buffer.erase(it->recv_buffer.begin(),
                          it->recv_buffer.begin() + static_cast<std::ptrdiff_t>(to_copy));
    return to_copy;
}

auto ConnectionMux::channel_count() const -> usize
{
    return channels_.size();
}

void ConnectionMux::update()
{
    if (!transport_) return;

    const usize buf_size = 65536;
    if (scratch_.size() < buf_size) {
        scratch_.resize(buf_size);
    }

    usize received = transport_->recv(scratch_.data(), buf_size);
    if (received < sizeof(u32)) return;

    u32 ch_id = 0;
    std::memcpy(&ch_id, scratch_.data(), sizeof(u32));

    auto it = std::find_if(channels_.begin(), channels_.end(),
                           [ch_id](const Channel& ch) {
                               return ch.id.value == ch_id && ch.active;
                           });
    if (it == channels_.end()) return;

    usize payload_size = received - sizeof(u32);
    if (payload_size > 0) {
        const u8* src = scratch_.data() + sizeof(u32);
        it->recv_buffer.insert(it->recv_buffer.end(), src, src + payload_size);
    }
}

} // namespace okn::network
