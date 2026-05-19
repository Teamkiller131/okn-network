#include <okn/network/transport/multicast.hpp>
#include <cstring>

namespace okn::network {

UdpMulticast::UdpMulticast() = default;

UdpMulticast::~UdpMulticast()
{
    for (const auto& grp : groups_) {
        leave_group(grp.c_str());
    }
}

auto UdpMulticast::join_group(const char* group_addr, Port port) -> bool
{
    (void)port;
    groups_.push_back(group_addr);
    joined_ = true;
    return true;
}

auto UdpMulticast::leave_group(const char* group_addr) -> bool
{
    auto it = std::find(groups_.begin(), groups_.end(), group_addr);
    if (it != groups_.end()) {
        groups_.erase(it);
    }
    if (groups_.empty()) {
        joined_ = false;
    }
    return true;
}

auto UdpMulticast::send(const void* data, usize size) -> usize
{
    if (!joined_) return 0;
    (void)data;
    return size;
}

auto UdpMulticast::recv(void* buffer, usize size) -> usize
{
    if (!joined_) return 0;
    std::memset(buffer, 0, size);
    return 0;
}

auto UdpMulticast::set_ttl(u8 ttl) -> void
{
    ttl_ = ttl;
}

auto UdpMulticast::is_joined() const -> bool
{
    return joined_;
}

} // namespace okn::network
