#include <doctest/doctest.h>
#include <okn/network/qos/priority.hpp>
#include <cstring>

using namespace okn::network;

TEST_CASE("okn::network::PriorityQueue - default construction")
{
    PriorityQueue pq;
    CHECK(pq.empty());
    CHECK(pq.size() == 0);
}

TEST_CASE("okn::network::PriorityQueue - push and pop basic")
{
    PriorityQueue pq;
    u8 data[] = {10, 20, 30};
    CHECK(pq.push(data, 3, PriorityLevel::normal));
    CHECK_FALSE(pq.empty());
    CHECK(pq.size() == 1);

    PriorityPacket pkt;
    CHECK(pq.pop(pkt));
    CHECK(pkt.level == PriorityLevel::normal);
    CHECK(pkt.data.size() == 3);
    CHECK(pkt.data[0] == 10);
    CHECK(pkt.data[2] == 30);
    CHECK(pq.empty());
}

TEST_CASE("okn::network::PriorityQueue - high priority served first")
{
    PriorityQueue pq;

    u8 low_data[] = {1};
    u8 high_data[] = {99};

    pq.push(low_data, 1, PriorityLevel::low);
    pq.push(high_data, 1, PriorityLevel::high);

    PriorityPacket pkt;
    CHECK(pq.pop(pkt));
    CHECK(pkt.level == PriorityLevel::high);
    CHECK(pkt.data[0] == 99);

    CHECK(pq.pop(pkt));
    CHECK(pkt.level == PriorityLevel::low);
    CHECK(pkt.data[0] == 1);
}

TEST_CASE("okn::network::PriorityQueue - same priority FIFO order")
{
    PriorityQueue pq;

    u8 d1[] = {1};
    u8 d2[] = {2};
    u8 d3[] = {3};

    pq.push(d1, 1, PriorityLevel::normal);
    pq.push(d2, 1, PriorityLevel::normal);
    pq.push(d3, 1, PriorityLevel::normal);

    PriorityPacket pkt;
    pq.pop(pkt);
    CHECK(pkt.data[0] == 1);
    pq.pop(pkt);
    CHECK(pkt.data[0] == 2);
    pq.pop(pkt);
    CHECK(pkt.data[0] == 3);
}

TEST_CASE("okn::network::PriorityQueue - pop on empty returns false")
{
    PriorityQueue pq;
    PriorityPacket pkt;
    CHECK_FALSE(pq.pop(pkt));
}

TEST_CASE("okn::network::PriorityQueue - peek does not consume")
{
    PriorityQueue pq;
    u8 data[] = {42};
    pq.push(data, 1, PriorityLevel::high);

    PriorityPacket pkt;
    CHECK(pq.peek(pkt));
    CHECK(pkt.data[0] == 42);
    CHECK(pq.size() == 1);

    pq.pop(pkt);
    CHECK(pq.empty());
}

TEST_CASE("okn::network::PriorityQueue - peek on empty returns false")
{
    PriorityQueue pq;
    PriorityPacket pkt;
    CHECK_FALSE(pq.peek(pkt));
}

TEST_CASE("okn::network::PriorityQueue - clear")
{
    PriorityQueue pq;
    u8 data[] = {1};
    pq.push(data, 1, PriorityLevel::high);
    pq.push(data, 1, PriorityLevel::normal);
    pq.push(data, 1, PriorityLevel::low);
    CHECK(pq.size() == 3);

    pq.clear();
    CHECK(pq.empty());
    CHECK(pq.size() == 0);
}

TEST_CASE("okn::network::PriorityQueue - push null data returns false")
{
    PriorityQueue pq;
    CHECK_FALSE(pq.push(nullptr, 10, PriorityLevel::normal));
}

TEST_CASE("okn::network::PriorityQueue - push zero size returns false")
{
    PriorityQueue pq;
    u8 data[] = {1};
    CHECK_FALSE(pq.push(data, 0, PriorityLevel::normal));
}

TEST_CASE("okn::network::PriorityQueue - many items interleaved priorities")
{
    PriorityQueue pq;

    for (int i = 0; i < 10; ++i) {
        u8 v = static_cast<u8>(i);
        pq.push(&v, 1, PriorityLevel::low);
    }
    for (int i = 0; i < 10; ++i) {
        u8 v = static_cast<u8>(100 + i);
        pq.push(&v, 1, PriorityLevel::high);
    }
    for (int i = 0; i < 10; ++i) {
        u8 v = static_cast<u8>(200 + i);
        pq.push(&v, 1, PriorityLevel::normal);
    }

    CHECK(pq.size() == 30);

    PriorityLevel last = PriorityLevel::high;
    bool order_valid = true;
    for (int i = 0; i < 30; ++i) {
        PriorityPacket pkt;
        pq.pop(pkt);
        if (static_cast<u8>(pkt.level) > static_cast<u8>(last)) {
            order_valid = false;
        }
        last = pkt.level;
    }
    CHECK(order_valid);
    CHECK(pq.empty());
}
