#pragma once

#include <thread>
#include <memory>

namespace okn::network {

// AsioAdapter wraps ASIO io_context with a background thread
// Uses pImpl to avoid exposing asio headers
class AsioAdapter {
public:
    AsioAdapter();
    ~AsioAdapter();

    AsioAdapter(const AsioAdapter&) = delete;
    AsioAdapter& operator=(const AsioAdapter&) = delete;

    auto run() -> void;
    void stop();

    /// Internal bridge for the transport sockets: returns the underlying
    /// asio::io_context as an opaque pointer (nullptr when built without ASIO),
    /// so they can construct their asio objects without <asio.hpp> leaking into
    /// this header. Cast back to asio::io_context* inside an ASIO translation unit.
    [[nodiscard]] auto native_context() noexcept -> void*;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::network
