#pragma once

#include <okn/network/network_types.hpp>
#include <vector>
#include <string>

namespace okn::network {

class UdpMulticast {
public:
    UdpMulticast();
    ~UdpMulticast();

    UdpMulticast(const UdpMulticast&) = delete;
    UdpMulticast& operator=(const UdpMulticast&) = delete;

    auto join_group(const char* group_addr, Port port) -> bool;
    auto leave_group(const char* group_addr) -> bool;
    auto send(const void* data, usize size) -> usize;
    auto recv(void* buffer, usize size) -> usize;
    auto set_ttl(u8 ttl) -> void;
    auto is_joined() const -> bool;

private:
    bool joined_ = false;
    u8 ttl_ = 1;
    std::vector<std::string> groups_;

#ifdef OKN_NET_HAS_ASIO
    struct MulticastImpl;
    MulticastImpl* impl_ = nullptr;
#endif
};

} // namespace okn::network
