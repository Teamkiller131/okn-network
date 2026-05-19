#include <okn/network/config/config_center.hpp>
#include <algorithm>

namespace okn::network {

// ── ConfigCenter ──

void ConfigCenter::set_int(const std::string& key, i64 value)
{
    Value v{};
    v.type = ValueType::Int;
    v.int_val = value;
    values_[key] = v;
    notify(key);
}

void ConfigCenter::set_float(const std::string& key, f64 value)
{
    Value v{};
    v.type = ValueType::Float;
    v.float_val = value;
    values_[key] = v;
    notify(key);
}

void ConfigCenter::set_string(const std::string& key, const std::string& value)
{
    Value v{};
    v.type = ValueType::String;
    v.str_val = value;
    values_[key] = v;
    notify(key);
}

void ConfigCenter::set_bool(const std::string& key, bool value)
{
    Value v{};
    v.type = ValueType::Bool;
    v.bool_val = value;
    values_[key] = v;
    notify(key);
}

auto ConfigCenter::get_int(const std::string& key, i64 default_val) const -> i64
{
    auto it = values_.find(key);
    if (it != values_.end() && it->second.type == ValueType::Int) {
        return it->second.int_val;
    }
    return default_val;
}

auto ConfigCenter::get_float(const std::string& key, f64 default_val) const -> f64
{
    auto it = values_.find(key);
    if (it != values_.end() && it->second.type == ValueType::Float) {
        return it->second.float_val;
    }
    return default_val;
}

auto ConfigCenter::get_string(const std::string& key, const std::string& default_val) const -> std::string
{
    auto it = values_.find(key);
    if (it != values_.end() && it->second.type == ValueType::String) {
        return it->second.str_val;
    }
    return default_val;
}

auto ConfigCenter::get_bool(const std::string& key, bool default_val) const -> bool
{
    auto it = values_.find(key);
    if (it != values_.end() && it->second.type == ValueType::Bool) {
        return it->second.bool_val;
    }
    return default_val;
}

auto ConfigCenter::has(const std::string& key) const -> bool
{
    return values_.find(key) != values_.end();
}

auto ConfigCenter::remove(const std::string& key) -> void
{
    values_.erase(key);
}

void ConfigCenter::clear()
{
    values_.clear();
    watchers_.clear();
}

auto ConfigCenter::watch(const std::string& key, ChangeCallback cb) -> void
{
    watchers_[key].push_back(std::move(cb));
}

void ConfigCenter::load_defaults()
{
    set_int("net.tcp.keepalive_sec", 60);
    set_int("net.tcp.max_connections", 1024);
    set_float("net.timeout.connect_sec", 5.0);
    set_float("net.timeout.idle_sec", 300.0);
    set_bool("net.compression.enabled", false);
    set_int("net.buffer.size", 65536);
    set_float("net.rate_limit_bytes_per_sec", 0.0);
}

void ConfigCenter::notify(const std::string& key)
{
    auto it = watchers_.find(key);
    if (it != watchers_.end()) {
        for (auto& cb : it->second) {
            if (cb) {
                cb(key);
            }
        }
    }
}

} // namespace okn::network
