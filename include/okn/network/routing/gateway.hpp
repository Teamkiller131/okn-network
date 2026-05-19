#pragma once

#include <okn/network/network_types.hpp>
#include <vector>
#include <string>

namespace okn::network {

class ITransport;

class Gateway {
public:
    struct Backend {
        NetAddress address;
        std::string name;
        bool healthy = true;
        u32 weight = 1;
    };

    Gateway();
    ~Gateway();

    Gateway(const Gateway&) = delete;
    Gateway& operator=(const Gateway&) = delete;

    auto listen(Port port) -> bool;
    auto connect_to_backend(const NetAddress& addr) -> bool;
    auto add_backend(const Backend& backend) -> void;
    auto remove_backend(const char* name) -> bool;
    auto backend_count() const -> usize;
    auto is_listening() const -> bool;

    void update();
    auto forward(const void* data, usize size) -> usize;

private:
    bool listening_ = false;
    Port port_ = 0;
    std::vector<Backend> backends_;
    std::vector<u8> buffer_;
};

} // namespace okn::network
