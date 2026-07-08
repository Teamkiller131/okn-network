#pragma once

// TickReplayer — the "replay" half of the determinism harness. Re-run the system and
// feed each tick's digest to check(); it compares against a recorded baseline in
// order and remembers the FIRST divergence (the tick a determinism bug bisects to).
// ok() is true only when every checked tick matched AND the whole baseline was
// consumed — a run that ends early is not a successful replay.

#include <okn/network/testkit/recorder.hpp>

namespace okn::network::testkit {

class TickReplayer {
public:
    static constexpr usize kNoMismatch = static_cast<usize>(-1);

    explicit TickReplayer(const TickRecorder& baseline) : baseline_(&baseline) {}

    // Compare the next tick's digest against the baseline. Returns true on a match.
    auto check(u64 hash) -> bool {
        const usize tick = pos_++;
        const bool match = tick < baseline_->size() && baseline_->hash(tick) == hash;
        if (!match && first_mismatch_ == kNoMismatch) { first_mismatch_ = tick; }
        return match;
    }

    [[nodiscard]] auto ticks_checked() const -> usize { return pos_; }
    [[nodiscard]] auto first_mismatch() const -> usize { return first_mismatch_; }
    [[nodiscard]] auto ok() const -> bool {
        return first_mismatch_ == kNoMismatch && pos_ == baseline_->size();
    }

private:
    const TickRecorder* baseline_;
    usize pos_ = 0;
    usize first_mismatch_ = kNoMismatch;
};

} // namespace okn::network::testkit
