#include <okn/network/routing/gateway.hpp>
#include <cstring>
#include <algorithm>

namespace okn::network {

Gateway::Gateway() = default;
Gateway::~Gateway() = default;

auto Gateway::listen(Port port) -> bool
{
    port_ = port;
    listening_ = true;
    return true;
}

auto Gateway::connect_to_backend(const NetAddress& addr) -> bool
{
    Backend b;
    b.address = addr;
    b.name = "backend_" + std::to_string(backends_.size());
    backends_.push_back(b);
    return true;
}

auto Gateway::add_backend(const Backend& backend) -> void
{
    backends_.push_back(backend);
}

auto Gateway::remove_backend(const char* name) -> bool
{
    auto it = std::find_if(backends_.begin(), backends_.end(),
                           [name](const Backend& b) { return b.name == name; });
    if (it != backends_.end()) {
        backends_.erase(it);
        return true;
    }
    return false;
}

auto Gateway::backend_count() const -> usize
{
    return backends_.size();
}

auto Gateway::is_listening() const -> bool
{
    return listening_;
}

void Gateway::update()
{
    (void)this;
}

auto Gateway::forward(const void* data, usize size) -> usize
{
    if (!listening_ || backends_.empty()) return 0;

    usize total_sent = 0;
    for (const auto& backend : backends_) {
        if (backend.healthy) {
            (void)data;
            total_sent += size;
            break;
        }
    }
    return total_sent;
}

} // namespace okn::network
