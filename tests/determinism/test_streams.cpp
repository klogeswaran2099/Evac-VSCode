// =============================================================================
// EVAC-SIM: Determinism Test - Per-Agent Streams
// =============================================================================

#include <catch2/catch_all.hpp>
#include "core/philox.hpp"
#include <unordered_set>

using namespace evacsim::determinism;

TEST_CASE("Streams: agent independence", "[streams][determinism]") {
    uint64_t seed = 0x123456789ABCDEF0ULL;
    const uint32_t num_agents = 100;

    // Generate first values from each agent
    std::vector<uint32_t> first_values(num_agents);
    for (uint32_t i = 0; i < num_agents; ++i) {
        Philox4x32 rng(seed, i);
        first_values[i] = rng();
    }

    // Generate again from each agent
    std::vector<uint32_t> second_values(num_agents);
    for (uint32_t i = 0; i < num_agents; ++i) {
        Philox4x32 rng(seed, i);
        second_values[i] = rng();
    }

    // Values should match for each agent
    for (uint32_t i = 0; i < num_agents; ++i) {
        REQUIRE(first_values[i] == second_values[i]);
    }
}

TEST_CASE("Streams: no collisions in 1000 agents", "[streams][determinism]") {
    uint64_t seed = 0x123456789ABCDEF0ULL;
    const uint32_t num_agents = 1000;
    const uint32_t draws_per_agent = 10;

    std::unordered_set<uint32_t> seen;

    for (uint32_t agent = 0; agent < num_agents; ++agent) {
        Philox4x32 rng(seed, agent);
        for (uint32_t draw = 0; draw < draws_per_agent; ++draw) {
            auto block = rng();
            for (uint32_t i = 0; i < 4; ++i) {
                uint32_t value = block[i];
                REQUIRE(seen.find(value) == seen.end());
                seen.insert(value);
            }
        }
    }

    // Should have 1000 * 10 * 4 = 40000 unique values
    REQUIRE(seen.size() == num_agents * draws_per_agent * 4);
}

TEST_CASE("Streams: order independence", "[streams][determinism]") {
    uint64_t seed = 0x123456789ABCDEF0ULL;
    const uint32_t num_agents = 10;

    // Generate in ascending order
    uint32_t ascending_sum = 0;
    for (uint32_t i = 0; i < num_agents; ++i) {
        Philox4x32 rng(seed, i);
        ascending_sum += rng();
    }

    // Generate in descending order
    uint32_t descending_sum = 0;
    for (uint32_t i = num_agents; i > 0; --i) {
        Philox4x32 rng(seed, i - 1);
        descending_sum += rng();
    }

    // Should be identical
    REQUIRE(ascending_sum == descending_sum);
}
