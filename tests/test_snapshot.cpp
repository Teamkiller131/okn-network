#include <doctest/doctest.h>
#include <okn/network/message/snapshot.hpp>

#include <vector>

using namespace okn::network;

namespace {

std::vector<u8> blob(std::initializer_list<int> bytes) {
    std::vector<u8> v;
    for (int b : bytes) { v.push_back(static_cast<u8>(b)); }
    return v;
}

bool same(const Snapshot& a, const Snapshot& b) {
    if (a.size() != b.size()) { return false; }
    for (const auto& e : a.entities()) {
        const EntityState* o = b.find(e.id);
        if (o == nullptr || o->data != e.data) { return false; }
    }
    return true;
}

} // namespace

TEST_CASE("okn::network::Snapshot - set/find/remove keep ids sorted and unique") {
    Snapshot s;
    auto d = blob({1, 2, 3});
    s.set(5, d.data(), d.size());
    s.set(2, d.data(), d.size());
    s.set(8, d.data(), d.size());
    s.set(2, d.data(), 2);            // replace id 2

    REQUIRE(s.size() == 3);
    CHECK(s.entities()[0].id == 2);
    CHECK(s.entities()[1].id == 5);
    CHECK(s.entities()[2].id == 8);
    CHECK(s.find(2)->data.size() == 2);

    s.remove(5);
    CHECK(s.size() == 2);
    CHECK(s.find(5) == nullptr);
}

TEST_CASE("okn::network::Snapshot - full encode/decode round-trip") {
    Snapshot s;
    auto a = blob({10, 20});
    auto b = blob({30, 40, 50});
    s.set(1, a.data(), a.size());
    s.set(7, b.data(), b.size());

    const auto bytes = s.encode_full(42);
    Snapshot out;
    u32 tick = 0;
    REQUIRE(out.decode_full(bytes, tick));
    CHECK(tick == 42);
    CHECK(same(s, out));
}

TEST_CASE("okn::network::Snapshot - delta carries adds/changes/removes; apply reproduces current") {
    Snapshot base;
    auto d1 = blob({1});
    auto d2 = blob({2});
    auto d3 = blob({3});
    base.set(1, d1.data(), d1.size());
    base.set(2, d2.data(), d2.size());
    base.set(3, d3.data(), d3.size());

    Snapshot cur;
    auto d2b = blob({2, 2});
    auto d4 = blob({4});
    cur.set(1, d1.data(), d1.size());     // unchanged
    cur.set(2, d2b.data(), d2b.size());   // changed
    cur.set(4, d4.data(), d4.size());     // added
    // id 3 is gone (removed)

    const auto delta = cur.encode_delta(base, /*tick*/ 2, /*base_tick*/ 1);

    Snapshot reconstructed = base;        // peer holds the baseline...
    u32 tick = 0;
    u32 base_tick = 0;
    REQUIRE(reconstructed.apply_delta(delta, tick, base_tick));   // ...and applies the delta
    CHECK(tick == 2);
    CHECK(base_tick == 1);
    CHECK(same(cur, reconstructed));

    // A no-op delta (no changes vs baseline) carries no entity bodies.
    const auto noop = base.encode_delta(base, 3, 1);
    Snapshot copy = base;
    u32 t2 = 0;
    u32 bt2 = 0;
    REQUIRE(copy.apply_delta(noop, t2, bt2));
    CHECK(same(base, copy));
    CHECK(noop.size() < delta.size());
}

TEST_CASE("okn::network::Snapshot - decode rejects truncated / wrong-type input") {
    Snapshot s;
    auto a = blob({9, 9, 9});
    s.set(1, a.data(), a.size());
    const auto full = s.encode_full(1);

    Snapshot out;
    u32 tick = 0;
    u32 base_tick = 0;
    std::vector<u8> trunc(full.begin(), full.begin() + full.size() / 2);
    CHECK_FALSE(out.decode_full(trunc, tick));        // truncated
    CHECK_FALSE(out.apply_delta(full, tick, base_tick)); // a FULL frame is not a DELTA
    CHECK_FALSE(out.decode_full({}, tick));           // empty
}
