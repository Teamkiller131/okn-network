#pragma once

#include <okn/network/network_types.hpp>
#include <chrono>

namespace okn::network {

class TimeSync {
public:
    struct Offset {
        f64 offset_ms = 0.0;
        f64 round_trip_ms = 0.0;
        bool valid = false;
    };

    TimeSync() = default;

    auto request_sync() -> void;
    auto process_response(u64 client_time, u64 server_time, u64 server_recv_time) -> Offset;
    auto latest_offset() const -> Offset;
    auto synchronized() const -> bool;
    auto sync_count() const -> u32;
    void reset();

private:
    Offset latest_offset_{};
    u64 last_request_time_ = 0;
    u32 sync_count_ = 0;
};

} // namespace okn::network
