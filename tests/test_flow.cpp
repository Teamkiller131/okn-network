#include <doctest/doctest.h>
#include <okn/network/flow/flow_control.hpp>
#include <thread>

using namespace okn::network;

TEST_CASE("okn::network::TokenBucket - default construction")
{
    TokenBucket tb;
    CHECK(tb.tokens() > 0.0f);
    CHECK(tb.available() > 0);
}

TEST_CASE("okn::network::TokenBucket - default config allows up to burst")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 1000.0f;
    cfg.burst_bytes = 100.0f;

    TokenBucket tb(cfg);
    CHECK(tb.tokens() == 100.0f);
    CHECK(tb.available() == 100);
}

TEST_CASE("okn::network::TokenBucket - consume drains tokens")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 1000.0f;
    cfg.burst_bytes = 500.0f;

    TokenBucket tb(cfg);
    CHECK(tb.consume(100));
    CHECK(tb.tokens() <= 400.0f);
    CHECK(tb.available() <= 400);
}

TEST_CASE("okn::network::TokenBucket - consume more than available fails")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 100.0f;
    cfg.burst_bytes = 50.0f;

    TokenBucket tb(cfg);
    CHECK(tb.consume(30));
    CHECK_FALSE(tb.consume(100));
}

TEST_CASE("okn::network::TokenBucket - refill adds tokens over time")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 1000.0f;
    cfg.burst_bytes = 50.0f;

    TokenBucket tb(cfg);
    tb.consume(50);
    CHECK(tb.tokens() < 1.0f);

    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    tb.refill();
    CHECK(tb.tokens() > 0.0f);
}

TEST_CASE("okn::network::TokenBucket - tokens capped at burst")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 100000.0f;
    cfg.burst_bytes = 100.0f;

    TokenBucket tb(cfg);
    tb.consume(100);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    tb.refill();
    CHECK(tb.tokens() <= 100.0f);
}

TEST_CASE("okn::network::TokenBucket - reset restores burst")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 1000.0f;
    cfg.burst_bytes = 200.0f;

    TokenBucket tb(cfg);
    tb.consume(200);
    tb.reset();
    CHECK(tb.tokens() == 200.0f);
    CHECK(tb.available() == 200);
}

TEST_CASE("okn::network::TokenBucket - available returns zero when empty")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 0.0f;
    cfg.burst_bytes = 0.0f;

    TokenBucket tb(cfg);
    CHECK(tb.tokens() == 0.0f);
    CHECK(tb.available() == 0);
}

TEST_CASE("okn::network::TokenBucket - configure updates settings")
{
    TokenBucket tb;
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 500.0f;
    cfg.burst_bytes = 100.0f;
    tb.configure(cfg);

    const auto& got = tb.config();
    CHECK(got.rate_bytes_per_sec == 500.0f);
    CHECK(got.burst_bytes == 100.0f);
}

TEST_CASE("okn::network::TokenBucket - consume zero always passes")
{
    TokenBucket::Config cfg;
    cfg.rate_bytes_per_sec = 0.0f;
    cfg.burst_bytes = 0.0f;

    TokenBucket tb(cfg);
    CHECK(tb.consume(0));
}
