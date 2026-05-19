#include <okn/network/upgrade/hot_upgrade.hpp>
#include <cstring>
#include <algorithm>
#include <chrono>

namespace okn::network {

HotUpgrade::HotUpgrade() = default;
HotUpgrade::~HotUpgrade() = default;

auto HotUpgrade::prepare_handoff() -> bool
{
    if (state_ != State::idle) return false;
    state_ = State::preparing;

    stored_states_.clear();

    state_ = State::handoff_ready;
    return true;
}

auto HotUpgrade::execute_handoff(HandoffData& out_data) -> bool
{
    if (state_ != State::handoff_ready) return false;

    out_data.connection_state.clear();
    out_data.session_state.clear();

    for (const auto& entry : stored_states_) {
        if (entry.key == "connection") {
            out_data.connection_state = entry.data;
        } else if (entry.key == "session") {
            out_data.session_state = entry.data;
        }
    }

    auto now = std::chrono::steady_clock::now();
    out_data.timestamp = static_cast<u64>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()).count());

    state_ = State::handoff_complete;
    return true;
}

auto HotUpgrade::receive_handoff(const HandoffData& data) -> bool
{
    if (state_ != State::idle) return false;

    state_ = State::preparing;

    if (!data.connection_state.empty()) {
        store_state("connection", data.connection_state.data(), data.connection_state.size());
    }
    if (!data.session_state.empty()) {
        store_state("session", data.session_state.data(), data.session_state.size());
    }

    state_ = State::handoff_complete;
    return true;
}

auto HotUpgrade::state() const -> State
{
    return state_;
}

auto HotUpgrade::store_state(const char* key, const void* data, usize size) -> void
{
    StateEntry entry;
    entry.key = key;
    const auto* bytes = static_cast<const u8*>(data);
    entry.data.assign(bytes, bytes + size);
    stored_states_.push_back(std::move(entry));
}

auto HotUpgrade::restore_state(const char* key, void* buffer, usize size) -> usize
{
    for (const auto& entry : stored_states_) {
        if (entry.key == key) {
            usize copy_size = std::min(size, entry.data.size());
            std::memcpy(buffer, entry.data.data(), copy_size);
            return copy_size;
        }
    }
    return 0;
}

void HotUpgrade::reset()
{
    state_ = State::idle;
    stored_states_.clear();
}

} // namespace okn::network
