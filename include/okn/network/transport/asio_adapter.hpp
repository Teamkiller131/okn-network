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

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace okn::network
