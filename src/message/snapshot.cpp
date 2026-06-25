#include <okn/network/message/snapshot.hpp>

#include <algorithm>
#include <cstring>

namespace okn::network {

namespace {

constexpr u32 kSnapMagic = 0x534E4150u;   // 'SNAP'
constexpr u8  kFull = 1;
constexpr u8  kDelta = 2;

void put_u8(std::vector<u8>& b, u8 v) { b.push_back(v); }
void put_u32(std::vector<u8>& b, u32 v) {
    const u8* p = reinterpret_cast<const u8*>(&v);
    b.insert(b.end(), p, p + sizeof(v));
}
void put_blob(std::vector<u8>& b, const std::vector<u8>& data) {
    put_u32(b, static_cast<u32>(data.size()));
    b.insert(b.end(), data.begin(), data.end());
}

struct Reader {
    const u8* p;
    const u8* end;
    auto u8v(u8& v) -> bool {
        if (end - p < 1) { return false; }
        v = *p++;
        return true;
    }
    auto u32v(u32& v) -> bool {
        if (end - p < static_cast<std::ptrdiff_t>(sizeof(u32))) { return false; }
        std::memcpy(&v, p, sizeof(u32));
        p += sizeof(u32);
        return true;
    }
    auto blob(std::vector<u8>& out) -> bool {
        u32 n = 0;
        if (!u32v(n)) { return false; }
        if (end - p < static_cast<std::ptrdiff_t>(n)) { return false; }
        out.assign(p, p + n);
        p += n;
        return true;
    }
};

} // namespace

void Snapshot::set(u32 id, const void* data, usize size)
{
    EntityState st;
    st.id = id;
    const u8* src = static_cast<const u8*>(data);
    if (data != nullptr && size > 0) { st.data.assign(src, src + size); }

    auto it = std::lower_bound(states_.begin(), states_.end(), id,
        [](const EntityState& e, u32 v) { return e.id < v; });
    if (it != states_.end() && it->id == id) { *it = std::move(st); }
    else { states_.insert(it, std::move(st)); }
}

void Snapshot::remove(u32 id)
{
    auto it = std::lower_bound(states_.begin(), states_.end(), id,
        [](const EntityState& e, u32 v) { return e.id < v; });
    if (it != states_.end() && it->id == id) { states_.erase(it); }
}

void Snapshot::clear() { states_.clear(); }

auto Snapshot::find(u32 id) const -> const EntityState*
{
    auto it = std::lower_bound(states_.begin(), states_.end(), id,
        [](const EntityState& e, u32 v) { return e.id < v; });
    return (it != states_.end() && it->id == id) ? &*it : nullptr;
}

auto Snapshot::encode_full(u32 tick) const -> std::vector<u8>
{
    std::vector<u8> b;
    put_u32(b, kSnapMagic);
    put_u8(b, kFull);
    put_u32(b, tick);
    put_u32(b, static_cast<u32>(states_.size()));
    for (const auto& e : states_) {
        put_u32(b, e.id);
        put_blob(b, e.data);
    }
    return b;
}

auto Snapshot::encode_delta(const Snapshot& baseline, u32 tick, u32 base_tick) const
    -> std::vector<u8>
{
    // Linear merge of two id-sorted lists into added/changed + removed.
    std::vector<const EntityState*> changed;
    std::vector<u32> removed;
    usize i = 0;
    usize j = 0;
    while (i < states_.size() && j < baseline.states_.size()) {
        const EntityState& cur = states_[i];
        const EntityState& base = baseline.states_[j];
        if (cur.id < base.id) { changed.push_back(&cur); ++i; }          // newly added
        else if (cur.id > base.id) { removed.push_back(base.id); ++j; }  // gone
        else {
            if (cur.data != base.data) { changed.push_back(&cur); }      // value changed
            ++i;
            ++j;
        }
    }
    for (; i < states_.size(); ++i) { changed.push_back(&states_[i]); }
    for (; j < baseline.states_.size(); ++j) { removed.push_back(baseline.states_[j].id); }

    std::vector<u8> b;
    put_u32(b, kSnapMagic);
    put_u8(b, kDelta);
    put_u32(b, tick);
    put_u32(b, base_tick);
    put_u32(b, static_cast<u32>(changed.size()));
    for (const EntityState* e : changed) {
        put_u32(b, e->id);
        put_blob(b, e->data);
    }
    put_u32(b, static_cast<u32>(removed.size()));
    for (u32 id : removed) { put_u32(b, id); }
    return b;
}

auto Snapshot::decode_full(const std::vector<u8>& bytes, u32& tick) -> bool
{
    Reader r{bytes.data(), bytes.data() + bytes.size()};
    u32 magic = 0;
    u8 type = 0;
    u32 count = 0;
    if (!r.u32v(magic) || magic != kSnapMagic) { return false; }
    if (!r.u8v(type) || type != kFull) { return false; }
    if (!r.u32v(tick)) { return false; }
    if (!r.u32v(count)) { return false; }

    std::vector<EntityState> parsed;
    parsed.reserve(count);
    for (u32 k = 0; k < count; ++k) {
        EntityState e;
        if (!r.u32v(e.id) || !r.blob(e.data)) { return false; }
        parsed.push_back(std::move(e));
    }
    // Trust the encoder's ordering but keep the invariant defensively.
    std::sort(parsed.begin(), parsed.end(),
              [](const EntityState& a, const EntityState& b2) { return a.id < b2.id; });
    states_ = std::move(parsed);
    return true;
}

auto Snapshot::apply_delta(const std::vector<u8>& bytes, u32& tick, u32& base_tick) -> bool
{
    Reader r{bytes.data(), bytes.data() + bytes.size()};
    u32 magic = 0;
    u8 type = 0;
    u32 n_changed = 0;
    if (!r.u32v(magic) || magic != kSnapMagic) { return false; }
    if (!r.u8v(type) || type != kDelta) { return false; }
    if (!r.u32v(tick)) { return false; }
    if (!r.u32v(base_tick)) { return false; }
    if (!r.u32v(n_changed)) { return false; }

    for (u32 k = 0; k < n_changed; ++k) {
        u32 id = 0;
        std::vector<u8> data;
        if (!r.u32v(id) || !r.blob(data)) { return false; }
        set(id, data.data(), data.size());
    }
    u32 n_removed = 0;
    if (!r.u32v(n_removed)) { return false; }
    for (u32 k = 0; k < n_removed; ++k) {
        u32 id = 0;
        if (!r.u32v(id)) { return false; }
        remove(id);
    }
    return true;
}

} // namespace okn::network
