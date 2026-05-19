#include <okn/network/transport/asio_adapter.hpp>

#ifdef OKN_NET_HAS_ASIO

#include <asio.hpp>

namespace okn::network {

struct AsioAdapter::Impl {
    asio::io_context io_ctx;
    asio::executor_work_guard<asio::io_context::executor_type> work;
    std::thread worker;

    Impl() : work(asio::make_work_guard(io_ctx)) {}
};

AsioAdapter::AsioAdapter()
    : impl_(std::make_unique<Impl>()) {}

AsioAdapter::~AsioAdapter() { stop(); }

auto AsioAdapter::run() -> void {
    auto& io = impl_->io_ctx;
    auto* ctx_ptr = &io;
    impl_->worker = std::thread([ctx_ptr] { ctx_ptr->run(); });
}

void AsioAdapter::stop() {
    impl_->work.reset();
    impl_->io_ctx.stop();
    if (impl_->worker.joinable()) impl_->worker.join();
}

} // namespace okn::network

#else
namespace okn::network {
struct AsioAdapter::Impl {};
AsioAdapter::AsioAdapter() : impl_(std::make_unique<Impl>()) {}
AsioAdapter::~AsioAdapter() = default;
auto AsioAdapter::run() -> void {}
void AsioAdapter::stop() {}
} // namespace okn::network
#endif
