#pragma once

#if defined(OKN_NET_HAS_ASIO)
#include <asio.hpp>
#endif

#include <thread>
#include <memory>

namespace okn::network {

class AsioAdapter {
public:
    AsioAdapter();
    ~AsioAdapter();

    AsioAdapter(const AsioAdapter&) = delete;
    AsioAdapter& operator=(const AsioAdapter&) = delete;

    auto run() -> void;
    void stop();
    auto get_context() -> asio::io_context&;

private:
    asio::io_context io_ctx_;
    asio::executor_work_guard<asio::io_context::executor_type> work_;
    std::thread worker_;
};

} // namespace okn::network
