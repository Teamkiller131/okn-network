#pragma once

#include <okn/network/transport/transport.hpp>
#include <utility>

namespace okn::network {

[[nodiscard]] auto create_loopback_pair() -> std::pair<std::unique_ptr<ITransport>, std::unique_ptr<ITransport>>;

} // namespace okn::network
