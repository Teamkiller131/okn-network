// The record/replay determinism harness: journal a run's per-tick digests, persist,
// reload, and replay — matching streams pass; a divergence reports its first tick.

#include <doctest/doctest.h>
#include <okn/network/testkit/recorder.hpp>
#include <okn/network/testkit/replayer.hpp>

#include <cstdio>

using okn::network::u64;
using okn::network::usize;
using okn::network::testkit::TickRecorder;
using okn::network::testkit::TickReplayer;

namespace {
// A stand-in deterministic per-tick digest (any LCG works — the harness is hash-agnostic).
auto fake_hash(u64 tick, u64 salt = 0) -> u64 { return (tick + salt) * 6364136223846793005ull + 1442695040888963407ull; }
}  // namespace

TEST_CASE("testkit: record -> save -> load -> replay reproduces bit-identically") {
    TickRecorder rec;
    for (u64 t = 0; t < 64; ++t) { rec.record(fake_hash(t)); }
    CHECK(rec.size() == 64);

    const char* path = "test_replay_journal.bin";
    REQUIRE(rec.save(path));

    TickRecorder loaded;
    REQUIRE(loaded.load(path));
    CHECK(loaded.size() == 64);
    CHECK(loaded.hashes() == rec.hashes());

    TickReplayer rep(loaded);
    bool all = true;
    for (u64 t = 0; t < 64; ++t) { all = rep.check(fake_hash(t)) && all; }
    CHECK(all);
    CHECK(rep.ok());
    CHECK(rep.first_mismatch() == TickReplayer::kNoMismatch);
    std::remove(path);
}

TEST_CASE("testkit: a divergent run reports its FIRST mismatching tick") {
    TickRecorder rec;
    for (u64 t = 0; t < 32; ++t) { rec.record(fake_hash(t)); }

    TickReplayer rep(rec);
    for (u64 t = 0; t < 32; ++t) {
        rep.check(t < 20 ? fake_hash(t) : fake_hash(t, /*salt=*/1));   // diverge at tick 20
    }
    CHECK_FALSE(rep.ok());
    CHECK(rep.first_mismatch() == 20);
}

TEST_CASE("testkit: an early-ending replay is not a successful one") {
    TickRecorder rec;
    for (u64 t = 0; t < 16; ++t) { rec.record(fake_hash(t)); }

    TickReplayer rep(rec);
    for (u64 t = 0; t < 8; ++t) { rep.check(fake_hash(t)); }   // only half the run
    CHECK(rep.first_mismatch() == TickReplayer::kNoMismatch);  // nothing mismatched...
    CHECK_FALSE(rep.ok());                                     // ...but the replay is incomplete
}
