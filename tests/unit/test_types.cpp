// =============================================================================
// EVAC-SIM: Unit Test - Types
// =============================================================================

#include <catch2/catch_all.hpp>
#include "core/types.hpp"

using namespace evacsim;

TEST_CASE("Vec2: basic operations", "[types][vec2]") {
    Vec2 a(3.0f, 4.0f);
    Vec2 b(1.0f, 2.0f);

    // Addition
    Vec2 c = a + b;
    REQUIRE(c.x == 4.0f);
    REQUIRE(c.y == 6.0f);

    // Subtraction
    Vec2 d = a - b;
    REQUIRE(d.x == 2.0f);
    REQUIRE(d.y == 2.0f);

    // Scalar multiplication
    Vec2 e = a * 2.0f;
    REQUIRE(e.x == 6.0f);
    REQUIRE(e.y == 8.0f);
}

TEST_CASE("Vec2: length", "[types][vec2]") {
    Vec2 a(3.0f, 4.0f);
    REQUIRE(a.length() == 5.0f);

    Vec2 b(0.0f, 0.0f);
    REQUIRE(b.length() == 0.0f);

    Vec2 c(1.0f, 0.0f);
    REQUIRE(c.length() == 1.0f);
}

TEST_CASE("Vec2: dot product", "[types][vec2]") {
    Vec2 a(1.0f, 0.0f);
    Vec2 b(0.0f, 1.0f);
    REQUIRE(a.dot(b) == 0.0f);

    Vec2 c(1.0f, 1.0f);
    REQUIRE(a.dot(c) == 1.0f);
}

TEST_CASE("Timeline: RSET calculation", "[types][timeline]") {
    Timeline t;
    t.t_det = 30.0f;
    t.t_warn = 10.0f;
    t.t_pre = 60.0f;
    t.t_trav = 120.0f;
    t.t_flow = 0.0f;

    REQUIRE(t.t_RSET() == 220.0f);
}

TEST_CASE("OccupantClass: enum values", "[types][occupant]") {
    REQUIRE(static_cast<uint8_t>(OccupantClass::ADULT) == 0);
    REQUIRE(static_cast<uint8_t>(OccupantClass::CHILD) == 1);
    REQUIRE(static_cast<uint8_t>(OccupantClass::ELDERLY) == 2);
    REQUIRE(static_cast<uint8_t>(OccupantClass::WHEELCHAIR) == 3);
    REQUIRE(static_cast<uint8_t>(OccupantClass::COUNT) == 4);
}
