#include <okn/network/transport/quic.hpp>
#include <cstring>

namespace okn::network {

QuicStream::QuicStream() = default;

QuicStream::~QuicStream()
{
    close();
}

auto QuicStream::connect(const NetAddress& addr) -> bool
{
    remote_ = addr;
#if defined(OKN_NET_HAS_MSQUIC)
    // Integration point for a real msquic connection (Registration/Configuration
    // open, ConnectionOpen + Start with ALPN, stream open). msquic is not wired
    // into this build, so this branch is not yet exercised.
    connected_ = false;
#else
    // QUIC requires msquic, which is not part of this build. The shipping reliable
    // transport is TCP/UDP + ReliabilityLayer (see ROADMAP §6 / COMPLETION_PLAN
    // Phase B). Report honestly that no connection was established rather than
    // pretending to be connected.
    connected_ = false;
#endif
    return connected_;
}

auto QuicStream::send(const void* data, usize size) -> usize
{
    if (!connected_) { return 0; }
    (void)data;
    (void)size;
    return 0;  // unreachable until a real msquic connection exists
}

auto QuicStream::recv(void* buffer, usize size) -> usize
{
    if (!connected_) { return 0; }
    (void)buffer;
    (void)size;
    return 0;  // unreachable until a real msquic connection exists
}

auto QuicStream::is_connected() const -> bool
{
    return connected_;
}

void QuicStream::close()
{
    connected_ = false;
#if defined(OKN_NET_HAS_MSQUIC)
    pimpl_ = nullptr;
#endif
}

void QuicStream::set_alpn(const char* /*protocol*/)
{
}

} // namespace okn::network
