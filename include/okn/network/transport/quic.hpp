#pragma once

#include <okn/network/network_types.hpp>
#include <memory>

namespace okn::network {

#if defined(OKN_NET_HAS_MSQUIC)
struct QuicImpl;
#endif

class QuicStream : public ITransport {
public:
    QuicStream();
    ~QuicStream() override;

    QuicStream(const QuicStream&) = delete;
    QuicStream& operator=(const QuicStream&) = delete;

    auto connect(const NetAddress& addr) -> bool;
    void set_alpn(const char* protocol);

    auto send(const void* data, usize size) -> usize override;
    auto recv(void* buffer, usize size) -> usize override;
    auto is_connected() const -> bool override;
    void close() override;

private:
    bool connected_ = false;
    NetAddress remote_{};

#if defined(OKN_NET_HAS_MSQUIC)
    void* pimpl_ = nullptr;
#endif
};

} // namespace okn::network
