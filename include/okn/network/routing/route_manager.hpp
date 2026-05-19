#pragma once

#include <okn/network/network_types.hpp>
#include <vector>

namespace okn::network {

class RouteManager {
public:
    struct Route {
        NetAddress address;
        u32 weight = 1;
        bool active = true;
    };

    RouteManager() = default;

    auto add_route(const Route& route) -> void;
    auto remove_route(usize index) -> bool;
    auto next_route() -> const Route*;
    auto route_count() const -> usize;
    auto current_index() const -> usize;
    void reset();

private:
    std::vector<Route> routes_;
    usize current_ = 0;
};

} // namespace okn::network
