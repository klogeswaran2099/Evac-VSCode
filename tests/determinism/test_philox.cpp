// =============================================================================
// EVAC-SIM: Determinism Test - Philox Core
// =============================================================================

#include <catch2/catch_all.hpp>
#include "core/philox.hpp"

using namespace evacsim::determinism;

TEST_CASE("Philox4x32: basic generation", "[philox][determinism]") {
    Philox4x32 rng(0x123456789ABCDEF0ULL);

    // Generate some numbers
    auto block = rng();
    REQUIRE(block.size() == 4);

    // Counter should have advanced
    REQUIRE(rng.counter()[0] == 1);
}

TEST_CASE("Philox4x32: reproducibility", "[philox][determinism]") {
    uint64_t seed = 0xDEADBEEFCAFEBABEULL;

    // First run
    Philox4x32 rng1(seed);
    auto block1 = rng1();

    // Second run with same seed
    Philox4x32 rng2(seed);
    auto block2 = rng2();

    // Should be identical
    REQUIRE(block1 == block2);
}

TEST_CASE("Philox4x32: uniformf in [0,1)", "[philox][determinism]") {
    Philox4x32 rng(0x123456789ABCDEF0ULL);

    for (int i = 0; i < 1000; ++i) {
        float f = rng.uniformf();
        REQUIRE(f >= 0.0f);
        REQUIRE(f < 1.0f);
    }
}

TEST_CASE("Philox4x32: uniform in [0,1)", "[philox][determinism]") {
    Philox4x32 rng(0x123456789ABCDEF0ULL);

    for (int i = 0; i < 1000; ++i) {
        double f = rng.uniform();
        REQUIRE(f >= 0.0);
        REQUIRE(f < 1.0);
    }
}

TEST_CASE("Philox4x32: range", "[philox][determinism]") {
    Philox4x32 rng(0x123456789ABCDEF0ULL);

    for (int n = 1; n <= 100; ++n) {
        for (int i = 0; i < 1000; ++i) {
            uint32_t r = rng.range(n);
            REQUIRE(r < n);
        }
    }
}

TEST_CASE("Philox4x32: state save/restore", "[philox][determinism]") {
    Philox4x32 rng1(0x123456789ABCDEF0ULL);
    Philox4x32 rng2(0x123456789ABCDEF0ULL);

    // Advance both
    rng1();
    rng1();
    rng1();

    // Save rng1 state
    auto counter = rng1.counter();
    auto key = rng1.key();

    // Advance rng2 the same
    rng2();
    rng2();
    rng2();

    // Restore rng1
    rng1.set_counter(counter);
    rng1.set_key(key);

    // They should now be identical
    auto block1 = rng1();
    auto block2 = rng2();
    REQUIRE(block1 == block2);
}

TEST_CASE("Philox4x32: per-agent streams", "[philox][determinism]") {
    uint64_t seed = 0x123456789ABCDEF0ULL;

    // Agent 0 stream
    Philox4x32 rng0(seed, 0);
    auto block0 = rng0();

    // Agent 1 stream (should be different)
    Philox4x32 rng1(seed, 1);
    auto block1 = rng1();

    // Agent 0 again (should be same as before)
    Philox4x32 rng0b(seed, 0);
    auto block0b = rng0b();

    // Agent 0 streams should match
    REQUIRE(block0 == block0b);

    // Agent 0 and 1 should be different
    // (Note: There's a very small chance they could match, but astronomically unlikely)
    REQUIRE((block0[0] != block1[0] || block0[1] != block1[1]));
}
