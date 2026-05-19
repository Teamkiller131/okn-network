#include <doctest/doctest.h>

#include <okn/network/message/message.hpp>
#include <okn/network/protocol/frame.hpp>

#include <cstring>
#include <vector>

using namespace okn::network;

// ── MessageSerializer ──

TEST_CASE("okn::network::MessageSerializer - serialize and deserialize round-trip")
{
    Message msg;
    msg.type = MessageType::kPing;
    msg.sequence = 42;
    msg.timestamp = 123456789;
    msg.payload = {0xAA, 0xBB, 0xCC};

    auto data = MessageSerializer::serialize(msg);
    auto restored = MessageSerializer::deserialize(data.data(), data.size());

    CHECK(restored.type == MessageType::kPing);
    CHECK(restored.sequence == 42);
    CHECK(restored.timestamp == 123456789);
    CHECK(restored.payload.size() == 3);
    CHECK(restored.payload[0] == 0xAA);
    CHECK(restored.payload[1] == 0xBB);
    CHECK(restored.payload[2] == 0xCC);
}

TEST_CASE("okn::network::MessageSerializer - all message types")
{
    std::vector<MessageType> types = {
        MessageType::kConnect,
        MessageType::kDisconnect,
        MessageType::kPing,
        MessageType::kPong,
        MessageType::kData,
        MessageType::kAck
    };

    for (auto t : types) {
        Message msg;
        msg.type = t;
        msg.sequence = 1;
        msg.timestamp = 100;

        auto data = MessageSerializer::serialize(msg);
        auto restored = MessageSerializer::deserialize(data.data(), data.size());
        CHECK(restored.type == t);
    }
}

TEST_CASE("okn::network::MessageSerializer - empty payload")
{
    Message msg;
    msg.type = MessageType::kAck;
    msg.sequence = 7;
    msg.timestamp = 999;

    auto data = MessageSerializer::serialize(msg);
    CHECK(data.size() == 18);

    auto restored = MessageSerializer::deserialize(data.data(), data.size());
    CHECK(restored.type == MessageType::kAck);
    CHECK(restored.sequence == 7);
    CHECK(restored.timestamp == 999);
    CHECK(restored.payload.empty());
}

TEST_CASE("okn::network::MessageSerializer - large payload")
{
    Message msg;
    msg.type = MessageType::kData;
    msg.sequence = 100;
    msg.timestamp = 555;
    msg.payload.resize(4096);
    for (usize i = 0; i < 4096; ++i) {
        msg.payload[i] = static_cast<u8>(i & 0xFF);
    }

    auto data = MessageSerializer::serialize(msg);
    auto restored = MessageSerializer::deserialize(data.data(), data.size());

    CHECK(restored.type == MessageType::kData);
    CHECK(restored.sequence == 100);
    CHECK(restored.timestamp == 555);
    CHECK(restored.payload.size() == 4096);
    CHECK(std::memcmp(restored.payload.data(), msg.payload.data(), 4096) == 0);
}

TEST_CASE("okn::network::MessageSerializer - deserialize truncated data")
{
    u8 truncated[2] = {0x01, 0x00};
    auto msg = MessageSerializer::deserialize(truncated, 2);
    CHECK(msg.type == MessageType::kData);
    CHECK(msg.sequence == 0);
    CHECK(msg.timestamp == 0);
    CHECK(msg.payload.empty());
}

// ── FrameCodec ──

TEST_CASE("okn::network::FrameCodec - encode and decode round-trip")
{
    FrameCodec codec;
    FrameHeader header;
    header.sequence = 1001;
    header.payload_size = 5;

    u8 payload[] = {10, 20, 30, 40, 50};
    auto encoded = codec.encode(header, payload, 5);

    auto decoded = codec.decode(encoded.data(), encoded.size());
    REQUIRE(decoded.has_value());

    auto& [decoded_header, decoded_payload] = *decoded;
    CHECK(decoded_header.magic == 0x4F4B4E4E);
    CHECK(decoded_header.sequence == 1001);
    CHECK(decoded_header.payload_size == 5);
    CHECK(decoded_payload.size() == 5);
    CHECK(std::memcmp(decoded_payload.data(), payload, 5) == 0);
}

TEST_CASE("okn::network::FrameCodec - decode with invalid magic")
{
    FrameCodec codec;
    FrameHeader header;
    header.magic = 0xDEADBEEF;

    auto encoded = codec.encode(header, nullptr, 0);
    auto decoded = codec.decode(encoded.data(), encoded.size());
    CHECK_FALSE(decoded.has_value());
}

TEST_CASE("okn::network::FrameCodec - decode with insufficient data")
{
    FrameCodec codec;
    u8 too_short[4] = {0x01, 0x02, 0x03, 0x04};
    auto decoded = codec.decode(too_short, 4);
    CHECK_FALSE(decoded.has_value());
}

TEST_CASE("okn::network::FrameCodec - empty payload")
{
    FrameCodec codec;
    FrameHeader header;
    header.sequence = 777;
    header.payload_size = 0;

    auto encoded = codec.encode(header, nullptr, 0);
    CHECK(encoded.size() == sizeof(FrameHeader));

    auto decoded = codec.decode(encoded.data(), encoded.size());
    REQUIRE(decoded.has_value());
    CHECK(decoded->second.empty());
}

TEST_CASE("okn::network::FrameCodec - payload truncated but header valid")
{
    FrameCodec codec;
    FrameHeader header;
    header.sequence = 555;
    header.payload_size = 100;

    auto encoded = codec.encode(header, "hello", 5);
    CHECK(encoded.size() == sizeof(FrameHeader) + 5);

    auto decoded = codec.decode(encoded.data(), encoded.size());
    REQUIRE(decoded.has_value());
    CHECK(decoded->second.size() == 5);
}

TEST_CASE("okn::network::FrameCodec - header_size")
{
    CHECK(FrameCodec::header_size() == sizeof(FrameHeader));
}
