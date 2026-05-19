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
    connected_ = true;
#else
    connected_ = true;
#endif
    return connected_;
}

auto QuicStream::send(const void* data, usize size) -> usize
{
    if (!connected_) return 0;
#if defined(OKN_NET_HAS_MSQUIC)
    return size;
#else
    (void)data;
    return size;
#endif
}

auto QuicStream::recv(void* buffer, usize size) -> usize
{
    if (!connected_) return 0;
#if defined(OKN_NET_HAS_MSQUIC)
    return 0;
#else
    std::memset(buffer, 0, size);
    return 0;
#endif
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
