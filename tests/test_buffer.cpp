#include <doctest/doctest.h>

#include <okn/network/buffer/ring_buffer.hpp>
#include <okn/network/buffer/chain_buffer.hpp>

#include <cstring>
#include <vector>

using namespace okn::network;

TEST_CASE("okn::network::RingBuffer - construction")
{
    RingBuffer rb(256);
    CHECK(rb.readable() == 0);
    CHECK(rb.writable() == 256);
}

TEST_CASE("okn::network::RingBuffer - write and read basic")
{
    RingBuffer rb(128);
    u8 data[] = {1, 2, 3, 4, 5};

    auto written = rb.write(data, 5);
    CHECK(written == 5);
    CHECK(rb.readable() == 5);

    u8 out[5] = {};
    auto read = rb.read(out, 5);
    CHECK(read == 5);
    CHECK(std::memcmp(out, data, 5) == 0);
    CHECK(rb.readable() == 0);
}

TEST_CASE("okn::network::RingBuffer - write more than capacity")
{
    RingBuffer rb(8);
    u8 data[16] = {};
    auto written = rb.write(data, 16);
    CHECK(written == 8);
    CHECK(rb.readable() == 8);
}

TEST_CASE("okn::network::RingBuffer - read more than available")
{
    RingBuffer rb(64);
    u8 data[] = {10, 20, 30};
    rb.write(data, 3);

    u8 out[10] = {};
    auto read = rb.read(out, 10);
    CHECK(read == 3);
}

TEST_CASE("okn::network::RingBuffer - peek does not consume")
{
    RingBuffer rb(64);
    u8 data[] = {42, 43, 44};
    rb.write(data, 3);

    u8 out[3] = {};
    auto peeked = rb.peek(out, 3);
    CHECK(peeked == 3);
    CHECK(std::memcmp(out, data, 3) == 0);
    CHECK(rb.readable() == 3);
}

TEST_CASE("okn::network::RingBuffer - skip")
{
    RingBuffer rb(64);
    u8 data[] = {1, 2, 3, 4, 5};
    rb.write(data, 5);
    rb.skip(2);
    CHECK(rb.readable() == 3);

    u8 out[3] = {};
    rb.read(out, 3);
    CHECK(out[0] == 3);
    CHECK(out[1] == 4);
    CHECK(out[2] == 5);
}

TEST_CASE("okn::network::RingBuffer - wrap around write")
{
    RingBuffer rb(8);
    u8 data1[] = {1, 2, 3, 4, 5};
    rb.write(data1, 5);

    u8 out1[5] = {};
    rb.read(out1, 5);

    u8 data2[] = {6, 7, 8, 9, 10, 11};
    auto written = rb.write(data2, 6);
    CHECK(written == 6);
    CHECK(rb.readable() == 6);

    u8 out2[6] = {};
    rb.read(out2, 6);
    CHECK(std::memcmp(out2, data2, 6) == 0);
}

TEST_CASE("okn::network::RingBuffer - wrap around read")
{
    RingBuffer rb(8);
    u8 data[] = {1, 2, 3, 4, 5, 6, 7, 8};
    rb.write(data, 8);

    u8 out1[3] = {};
    rb.read(out1, 3);

    u8 data2[] = {9, 10, 11};
    rb.write(data2, 3);

    u8 out2[8] = {};
    auto read = rb.read(out2, 8);
    CHECK(read == 8);
    CHECK(out2[0] == 4);
    CHECK(out2[5] == 9);
}

TEST_CASE("okn::network::RingBuffer - clear")
{
    RingBuffer rb(64);
    u8 data[] = {1, 2, 3};
    rb.write(data, 3);
    rb.clear();
    CHECK(rb.readable() == 0);
    CHECK(rb.writable() == 64);
}

TEST_CASE("okn::network::ChainBuffer - push and extract")
{
    ChainBuffer cb;
    u8 data[] = {10, 20, 30, 40, 50};
    cb.push_back(data, 5);
    CHECK(cb.total_size() == 5);

    u8 out[5] = {};
    auto extracted = cb.extract(out, 5);
    CHECK(extracted == 5);
    CHECK(std::memcmp(out, data, 5) == 0);
    CHECK(cb.total_size() == 0);
}

TEST_CASE("okn::network::ChainBuffer - multiple segments")
{
    ChainBuffer cb;
    u8 data1[] = {1, 2, 3};
    u8 data2[] = {4, 5, 6};
    u8 data3[] = {7, 8};
    cb.push_back(data1, 3);
    cb.push_back(data2, 3);
    cb.push_back(data3, 2);
    CHECK(cb.total_size() == 8);

    u8 out[8] = {};
    auto extracted = cb.extract(out, 8);
    CHECK(extracted == 8);

    u8 expected[] = {1, 2, 3, 4, 5, 6, 7, 8};
    CHECK(std::memcmp(out, expected, 8) == 0);
}

TEST_CASE("okn::network::ChainBuffer - extract partial")
{
    ChainBuffer cb;
    u8 data[] = {1, 2, 3, 4, 5};
    cb.push_back(data, 5);

    u8 out[3] = {};
    auto extracted = cb.extract(out, 3);
    CHECK(extracted == 3);
    CHECK(out[0] == 1);
    CHECK(out[1] == 2);
    CHECK(out[2] == 3);
    CHECK(cb.total_size() == 0);
}

TEST_CASE("okn::network::ChainBuffer - clear")
{
    ChainBuffer cb;
    u8 data[] = {1, 2, 3};
    cb.push_back(data, 3);
    cb.clear();
    CHECK(cb.total_size() == 0);
}

TEST_CASE("okn::network::ChainBuffer - segments view")
{
    ChainBuffer cb;
    u8 data1[] = {10, 20};
    u8 data2[] = {30, 40, 50};
    cb.push_back(data1, 2);
    cb.push_back(data2, 3);

    const auto& segs = cb.segments();
    CHECK(segs.size() == 2);
    CHECK(segs[0].size == 2);
    CHECK(segs[1].size == 3);
    CHECK(segs[0].data[0] == 10);
    CHECK(segs[0].data[1] == 20);
    CHECK(segs[1].data[0] == 30);
    CHECK(segs[1].data[2] == 50);
}

TEST_CASE("okn::network::ChainBuffer - extract with empty chain")
{
    ChainBuffer cb;
    u8 out[10] = {};
    auto extracted = cb.extract(out, 10);
    CHECK(extracted == 0);
}

TEST_CASE("okn::network::ChainBuffer - extract with max_size zero")
{
    ChainBuffer cb;
    u8 data[] = {1, 2, 3};
    cb.push_back(data, 3);
    u8 out[10] = {};
    auto extracted = cb.extract(out, 0);
    CHECK(extracted == 0);
    CHECK(cb.total_size() == 3);
}
