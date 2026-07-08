#include <doctest/doctest.h>
#include <okn/network/testkit/fault_inject.hpp>
#include <vector>

using namespace okn::network;

TEST_CASE("okn::network::FaultInjector - default construction")
{
    FaultInjector fi;
    CHECK(fi.total_dropped() == 0);
    CHECK(fi.total_duplicated() == 0);
}

TEST_CASE("okn::network::FaultInjector - disabled by default")
{
    FaultInjector fi;
    auto dropped = fi.should_drop();
    CHECK_FALSE(dropped);
}

TEST_CASE("okn::network::FaultInjector - a fixed seed reproduces the fault stream")
{
    // The record/replay guarantee: two injectors with the same nonzero seed make
    // identical drop decisions over a partial-loss configuration.
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.packet_loss_rate = 0.5f;

    FaultInjector a(1234u);
    FaultInjector b(1234u);
    a.configure(cfg);
    b.configure(cfg);

    for (int i = 0; i < 200; ++i) {
        CHECK(a.should_drop() == b.should_drop());
    }
}

TEST_CASE("okn::network::FaultInjector - zero loss rate does not drop")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.packet_loss_rate = 0.0f;
    fi.configure(cfg);

    for (int i = 0; i < 100; ++i) {
        CHECK_FALSE(fi.should_drop());
    }
}

TEST_CASE("okn::network::FaultInjector - 100% loss rate always drops")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.packet_loss_rate = 1.0f;
    fi.configure(cfg);

    for (int i = 0; i < 50; ++i) {
        CHECK(fi.should_drop());
    }
}

TEST_CASE("okn::network::FaultInjector - drops counted")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.packet_loss_rate = 1.0f;
    fi.configure(cfg);

    for (int i = 0; i < 10; ++i) {
        fi.should_drop();
    }
    CHECK(fi.total_dropped() == 10);
}

TEST_CASE("okn::network::FaultInjector - reset stats")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.packet_loss_rate = 1.0f;
    fi.configure(cfg);
    fi.should_drop();
    fi.should_drop();
    fi.reset_stats();
    CHECK(fi.total_dropped() == 0);
}

TEST_CASE("okn::network::FaultInjector - duplicates counted")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.duplicate_rate = 1.0f;
    fi.configure(cfg);

    for (int i = 0; i < 5; ++i) {
        fi.should_duplicate();
    }
    CHECK(fi.total_duplicated() == 5);
}

TEST_CASE("okn::network::FaultInjector - latency returns value in range")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.latency_ms_min = 10.0f;
    cfg.latency_ms_max = 20.0f;
    fi.configure(cfg);

    for (int i = 0; i < 100; ++i) {
        f32 lat = fi.latency_ms();
        CHECK(lat >= 10.0f);
        CHECK(lat <= 20.0f);
    }
}

TEST_CASE("okn::network::FaultInjector - latency zero when disabled")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.latency_ms_min = 10.0f;
    cfg.latency_ms_max = 20.0f;
    cfg.enabled = false;
    fi.configure(cfg);
    CHECK(fi.latency_ms() == 0.0f);
}

TEST_CASE("okn::network::FaultInjector - jitter applied")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.latency_ms_min = 50.0f;
    cfg.latency_ms_max = 50.0f;
    cfg.jitter_ms = 10.0f;
    fi.configure(cfg);

    bool has_jitter = false;
    for (int i = 0; i < 100; ++i) {
        f32 lat = fi.latency_ms();
        if (lat != 50.0f) {
            has_jitter = true;
        }
        CHECK(lat >= 40.0f);
        CHECK(lat <= 60.0f);
    }
    CHECK(has_jitter);
}

TEST_CASE("okn::network::FaultInjector - process outgoing with no faults")
{
    FaultInjector fi;
    u8 data[] = {1, 2, 3, 4, 5};
    std::vector<u8> out;

    CHECK(fi.process_outgoing(data, 5, out));
    CHECK(out.size() == 5);
    CHECK(out[0] == 1);
    CHECK(out[4] == 5);
}

TEST_CASE("okn::network::FaultInjector - process outgoing with 100% loss")
{
    FaultInjector fi;
    FaultInjector::Config cfg;
    cfg.enabled = true;
    cfg.packet_loss_rate = 1.0f;
    fi.configure(cfg);

    u8 data[] = {1, 2, 3};
    std::vector<u8> out;
    CHECK_FALSE(fi.process_outgoing(data, 3, out));
}

TEST_CASE("okn::network::FaultInjector - config returns reference")
{
    FaultInjector fi;
    const auto& cfg = fi.config();
    CHECK_FALSE(cfg.enabled);
    CHECK(cfg.packet_loss_rate == 0.0f);
    CHECK(cfg.latency_ms_min == 0.0f);
}
