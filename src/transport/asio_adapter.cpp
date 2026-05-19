#include <okn/network/transport/asio_adapter.hpp>

namespace okn::network {

AsioAdapter::AsioAdapter()
    : work_(asio::make_work_guard(io_ctx_))
{
}

AsioAdapter::~AsioAdapter()
{
    stop();
}

auto AsioAdapter::run() -> void
{
    worker_ = std::thread([this] {
        io_ctx_.run();
    });
}

void AsioAdapter::stop()
{
    work_.reset();
    io_ctx_.stop();
    if (worker_.joinable()) {
        worker_.join();
    }
}

auto AsioAdapter::get_context() -> asio::io_context&
{
    return io_ctx_;
}

} // namespace okn::network
