#pragma once

#include <okn/network/network_types.hpp>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

namespace okn::network {

class ConfigCenter {
public:
    using ChangeCallback = std::function<void(const std::string& key)>;

    ConfigCenter() = default;

    auto set_int(const std::string& key, i64 value) -> void;
    auto set_float(const std::string& key, f64 value) -> void;
    auto set_string(const std::string& key, const std::string& value) -> void;
    auto set_bool(const std::string& key, bool value) -> void;

    auto get_int(const std::string& key, i64 default_val = 0) const -> i64;
    auto get_float(const std::string& key, f64 default_val = 0.0) const -> f64;
    auto get_string(const std::string& key, const std::string& default_val = "") const -> std::string;
    auto get_bool(const std::string& key, bool default_val = false) const -> bool;

    auto has(const std::string& key) const -> bool;
    auto remove(const std::string& key) -> void;
    void clear();

    auto watch(const std::string& key, ChangeCallback cb) -> void;

    void load_defaults();

private:
    enum class ValueType { Int, Float, String, Bool };

    struct Value {
        ValueType type;
        i64 int_val = 0;
        f64 float_val = 0.0;
        std::string str_val;
        bool bool_val = false;
    };

    std::unordered_map<std::string, Value> values_;
    std::unordered_map<std::string, std::vector<ChangeCallback>> watchers_;

    void notify(const std::string& key);
};

} // namespace okn::network
