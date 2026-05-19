#include <okn/network/time/time_sync.hpp>
#include <chrono>

namespace okn::network {

auto TimeSync::request_sync() -> void
{
    auto now = std::chrono::steady_clock::now();
    last_request_time_ = static_cast<u64>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count());
}

auto TimeSync::process_response(u64 client_time, u64 server_time, u64 server_recv_time) -> Offset
{
    auto now = std::chrono::steady_clock::now();
    u64 current_time = static_cast<u64>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count());

    Offset result;
    f64 total_elapsed = static_cast<f64>(current_time - client_time);
    f64 server_elapsed = static_cast<f64>(server_time - server_recv_time);
    result.round_trip_ms = total_elapsed - server_elapsed;

    result.offset_ms = ((static_cast<f64>(server_recv_time - client_time)) +
                        (static_cast<f64>(server_time - current_time))) / 2.0;
    result.valid = true;

    latest_offset_ = result;
    ++sync_count_;

    return result;
}

auto TimeSync::latest_offset() const -> Offset
{
    return latest_offset_;
}

auto TimeSync::synchronized() const -> bool
{
    return sync_count_ > 0 && latest_offset_.valid;
}

auto TimeSync::sync_count() const -> u32
{
    return sync_count_;
}

void TimeSync::reset()
{
    latest_offset_ = Offset{};
    last_request_time_ = 0;
    sync_count_ = 0;
}

} // namespace okn::network
