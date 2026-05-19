#include <okn/network/routing/route_manager.hpp>
#include <algorithm>

namespace okn::network {

auto RouteManager::add_route(const Route& route) -> void
{
    routes_.push_back(route);
}

auto RouteManager::remove_route(usize index) -> bool
{
    if (index >= routes_.size()) return false;
    routes_.erase(routes_.begin() + static_cast<std::ptrdiff_t>(index));
    if (current_ >= routes_.size() && !routes_.empty()) {
        current_ = 0;
    }
    return true;
}

auto RouteManager::next_route() -> const Route*
{
    if (routes_.empty()) return nullptr;

    for (usize i = 0; i < routes_.size(); ++i) {
        current_ = (current_ + 1) % routes_.size();
        if (routes_[current_].active) {
            return &routes_[current_];
        }
    }

    return &routes_[current_];
}

auto RouteManager::route_count() const -> usize
{
    return routes_.size();
}

auto RouteManager::current_index() const -> usize
{
    return current_;
}

void RouteManager::reset()
{
    routes_.clear();
    current_ = 0;
}

} // namespace okn::network
