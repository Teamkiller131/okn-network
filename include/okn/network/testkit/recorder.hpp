#pragma once

// TickRecorder — the "record" half of the determinism harness (ROADMAP §7:
// record/replay + state-hash, built once and reused for scheduler/physics/netcode).
// A run journals one u64 per tick (typically okn-ecs state_hash of the authoritative
// World); the journal persists to disk so a later run can replay against it.
// Deliberately hash-agnostic: it stores u64s, not Worlds — any deterministic system
// with a per-tick digest can use it. Pair with TickReplayer (replayer.hpp).

#include <okn/network/network_types.hpp>

#include <cstdio>
#include <string>
#include <vector>

namespace okn::network::testkit {

class TickRecorder {
public:
    void record(u64 hash) { hashes_.push_back(hash); }
    void clear() { hashes_.clear(); }

    [[nodiscard]] auto size() const -> usize { return hashes_.size(); }
    [[nodiscard]] auto hash(usize tick) const -> u64 {
        return tick < hashes_.size() ? hashes_[tick] : 0;
    }
    [[nodiscard]] auto hashes() const -> const std::vector<u64>& { return hashes_; }

    // Binary journal: [u32 magic 'TKR1'][u32 count][count x u64]. Host-endian,
    // same-build replay data (the same scope as the EKO1 scene format).
    auto save(const std::string& path) const -> bool {
        std::FILE* f = std::fopen(path.c_str(), "wb");
        if (f == nullptr) { return false; }
        const u32 magic = 0x31524B54u;   // 'TKR1'
        const u32 count = static_cast<u32>(hashes_.size());
        bool ok = std::fwrite(&magic, sizeof(magic), 1, f) == 1
               && std::fwrite(&count, sizeof(count), 1, f) == 1;
        if (ok && count > 0) {
            ok = std::fwrite(hashes_.data(), sizeof(u64), count, f) == count;
        }
        std::fclose(f);
        return ok;
    }
    auto load(const std::string& path) -> bool {
        std::FILE* f = std::fopen(path.c_str(), "rb");
        if (f == nullptr) { return false; }
        u32 magic = 0, count = 0;
        bool ok = std::fread(&magic, sizeof(magic), 1, f) == 1
               && std::fread(&count, sizeof(count), 1, f) == 1
               && magic == 0x31524B54u;
        std::vector<u64> loaded;
        if (ok && count > 0) {
            loaded.resize(count);
            ok = std::fread(loaded.data(), sizeof(u64), count, f) == count;
        }
        std::fclose(f);
        if (ok) { hashes_ = std::move(loaded); }
        return ok;
    }

private:
    std::vector<u64> hashes_;
};

} // namespace okn::network::testkit
