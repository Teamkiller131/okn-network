#pragma once

#include <okn/network/network_types.hpp>
#include <vector>

namespace okn::network {

// One entity's replicated state: a stable id plus an opaque component blob. A game
// serializes whatever ECS components it wants to replicate into `data`.
struct EntityState {
    u32 id = 0;
    std::vector<u8> data;
};

// A set of entity states at a tick — the unit of game-state replication. Kept
// sorted by id so encoding is deterministic and delta-diffing is a linear merge.
//
// Usage: each tick, build a Snapshot from the authoritative ECS, encode_delta()
// against the last snapshot the peer acked, and send it. The peer apply_delta()s
// it onto its copy of that baseline, then writes the entity blobs back into its ECS.
class Snapshot {
public:
    void set(u32 id, const void* data, usize size);   // add or replace an entity's state
    void remove(u32 id);
    void clear();

    [[nodiscard]] auto entities() const -> const std::vector<EntityState>& { return states_; }
    [[nodiscard]] auto find(u32 id) const -> const EntityState*;
    [[nodiscard]] auto size() const -> usize { return states_.size(); }

    // Serialize the FULL snapshot (every entity) to bytes.
    [[nodiscard]] auto encode_full(u32 tick) const -> std::vector<u8>;

    // Serialize only what changed vs `baseline`: added/changed entities + removed
    // ids. `base_tick` records which baseline the delta is against.
    [[nodiscard]] auto encode_delta(const Snapshot& baseline, u32 tick,
                                    u32 base_tick) const -> std::vector<u8>;

    // Replace this snapshot's contents with a decoded FULL snapshot.
    auto decode_full(const std::vector<u8>& bytes, u32& tick) -> bool;

    // Apply a delta (encoded with THIS snapshot as the baseline) in place, turning
    // the baseline into the new state. Reports the delta's tick + base_tick.
    auto apply_delta(const std::vector<u8>& bytes, u32& tick, u32& base_tick) -> bool;

private:
    std::vector<EntityState> states_;   // invariant: sorted ascending by id, unique ids
};

} // namespace okn::network
