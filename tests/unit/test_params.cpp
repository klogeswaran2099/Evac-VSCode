// =============================================================================
// EVAC-SIM: Unit Test - Parameters
// =============================================================================

#include <catch2/catch_all.hpp>
#include "core/params.hpp"

using namespace evacsim::params;

TEST_CASE("SFPE: speed calculation at zero density", "[params][sfpe]") {
    SFPEParams p;
    p.k_corridor_ms = 1.40f;
    p.a_m2_per_person = 0.266f;

    float speed = sfpe_speed(p, 0.0f);
    REQUIRE(speed == 1.40f);  // Free-flow speed
}

TEST_CASE("SFPE: speed calculation at jam density", "[params][sfpe]") {
    SFPEParams p;
    p.k_corridor_ms = 1.40f;
    p.a_m2_per_person = 0.266f;

    float speed = sfpe_speed(p, 4.0f);  // Above jam density
    REQUIRE(speed == 0.0f);
}

TEST_CASE("SFPE: speed calculation at max flow density", "[params][sfpe]") {
    SFPEParams p;
    p.k_corridor_ms = 1.40f;
    p.a_m2_per_person = 0.266f;
    p.density_max_flow_pm2 = 1.88f;  // 1/(2a)

    float speed = sfpe_speed(p, p.density_max_flow_pm2);
    REQUIRE(speed > 0.0f);
    REQUIRE(speed < p.k_corridor_ms);
}

TEST_CASE("Weidmann: speed calculation", "[params][weidmann]") {
    WeidmannParams p;
    p.v0_ref_ms = 1.34f;
    p.beta_per_m = 1.913f;
    p.density_jam_pm2 = 5.4f;

    // At zero density
    float speed_zero = weidmann_speed(p, 0.0f);
    REQUIRE(speed_zero == p.v0_ref_ms);

    // At jam density
    float speed_jam = weidmann_speed(p, p.density_jam_pm2);
    REQUIRE(speed_jam < 0.1f);  // Nearly zero
}

TEST_CASE("Effective width: basic", "[params][width]") {
    float clear_width = 1.0f;
    float boundary_layer = 0.15f;

    float effective = effective_width(clear_width, boundary_layer);
    REQUIRE(effective == 0.70f);
}

TEST_CASE("Effective width: zero clear width", "[params][width]") {
    float effective = effective_width(0.0f, 0.15f);
    REQUIRE(effective == 0.0f);
}
