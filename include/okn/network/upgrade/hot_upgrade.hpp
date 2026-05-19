#pragma once

#include <okn/network/network_types.hpp>
#include <vector>

namespace okn::network {

class HotUpgrade {
public:
    enum class State {
        idle,
        preparing,
        handoff_ready,
        handoff_complete,
        failed
    };

    struct HandoffData {
        std::vector<u8> connection_state;
        std::vector<u8> session_state;
        u64 timestamp = 0;
    };

    HotUpgrade();
    ~HotUpgrade();

    HotUpgrade(const HotUpgrade&) = delete;
    HotUpgrade& operator=(const HotUpgrade&) = delete;

    auto prepare_handoff() -> bool;
    auto execute_handoff(HandoffData& out_data) -> bool;
    auto receive_handoff(const HandoffData& data) -> bool;
    auto state() const -> State;
    auto store_state(const char* key, const void* data, usize size) -> void;
    auto restore_state(const char* key, void* buffer, usize size) -> usize;

    void reset();

private:
    State state_ = State::idle;

    struct StateEntry {
        std::string key;
        std::vector<u8> data;
    };

    std::vector<StateEntry> stored_states_;
};

} // namespace okn::network
