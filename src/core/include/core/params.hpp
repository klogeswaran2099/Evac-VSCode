// =============================================================================
// EVAC-SIM: Parameter System
// =============================================================================
//
// This is the SINGLE SOURCE OF TRUTH for all physics constants.
// No hardcoded constants in C++ (FR-24); everything comes from here.
//
// All parameters are loaded from params/*.toml files at runtime.
// Each parameter has a provenance tag:
//   [P1] = Primary source in hand
//   [P2] = Secondary sources, pending primary verification
//   [P3] = Engineering judgment (barred from compliance output)
//
// Parameter files:
//   - sfpe.toml: SFPE hydraulic model parameters
//   - weidmann.toml: Density-speed relation
//   - profiles.toml: Occupant profiles
//   - premovement.toml: Pre-evacuation timing
//   - sleeping.toml: Sleeping occupant model
//   - notification.toml: Notification timing
//   - orca.toml: ORCA collision avoidance
//   - contact.toml: Contact force model
//   - impatience.toml: Impatience mechanism
//   - codes.toml: Building code compliance
//   - presets.toml: Scenario presets
//
// =============================================================================

#pragma once

#include "types.hpp"
#include <string>
#include <unordered_map>

namespace evacsim {
namespace params {

// =============================================================================
// SFPE Hydraulic Model Parameters
// =============================================================================

struct SFPEParams {
    // Global constants (Eq. 59.5)
    float32 a_m2_per_person = 0.266f;  // Space requirement constant [P1]
    float32 density_unimpeded_pm2 = 0.54f;  // [P1]
    float32 density_jam_pm2 = 3.76f;  // [P1] = 1/a
    float32 density_max_flow_pm2 = 1.88f;  // [P1] = 1/(2a)

    // Design guidance thresholds
    float32 density_design_low_pm2 = 0.54f;  // [P1]
    float32 density_design_high_pm2 = 2.0f;  // [P1]
    float32 density_fruin_C_pm2 = 1.08f;  // [P2]
    float32 density_fruin_D_pm2 = 2.17f;  // [P2]

    // Component speeds (k values)
    float32 k_corridor_ms = 1.40f;  // [P1]
    float32 k_stair_standard_ms = 1.00f;  // [P1]

    // Boundary layer widths (Table 59.1)
    float32 bl_seat_m = 0.0f;  // [P1]
    float32 bl_handrail_m = 0.09f;  // [P1]
    float32 bl_corridor_m = 0.20f;  // [P1]
    float32 bl_obstacle_m = 0.10f;  // [P1]
    float32 bl_door_m = 0.15f;  // [P1]
    float32 bl_concourse_m = 0.46f;  // [P1] ⚠ OCR caution

    // Flow thresholds
    float32 flow_threshold_low_s = 0.33f;  // [P1]
    float32 flow_threshold_high_s = 2.0f;  // [P1]
};

// =============================================================================
// Weidmann Density-Speed Relation
// =============================================================================

struct WeidmannParams {
    // Fundamental diagram parameters
    float32 v0_ref_ms = 1.34f;  // Free-flow speed reference [P1]
    float32 beta_per_m = 1.913f;  // Decay constant [P1]
    float32 density_jam_pm2 = 5.4f;  // Jam density [P1]

    // Speed calculation: v(D) = v0 * exp(-beta * (D/D_jam))
    // v0: free-flow speed at D=0
    // beta: shape parameter
    // D_jam: jam density
};

// =============================================================================
// Occupant Profile Parameters
// =============================================================================

struct ProfileParams {
    // Shoulder width (meters)
    float32 shoulder_width_adult_m = 0.46f;  // [P2]
    float32 shoulder_width_child_m = 0.35f;  // [P2]
    float32 shoulder_width_elderly_m = 0.46f;  // [P2]

    // Body depth (meters)
    float32 body_depth_adult_m = 0.30f;  // [P2]
    float32 body_depth_child_m = 0.25f;  // [P2]
    float32 body_depth_elderly_m = 0.30f;  // [P2]

    // Mass (kg)
    float32 mass_adult_kg = 73.4f;  // [P2]
    float32 mass_child_kg = 37.4f;  // [P2]
    float32 mass_elderly_kg = 73.4f;  // [P2]

    // Free-flow speeds (m/s)
    float32 speed_adult_level_ms = 1.28f;  // [P1]
    float32 speed_adult_stair_up_ms = 0.71f;  // [P2]
    float32 speed_adult_stair_down_ms = 0.89f;  // [P2]
    float32 speed_child_level_ms = 1.07f;  // [P2]
    float32 speed_elderly_level_ms = 1.28f;  // [P1]
    float32 speed_elderly_stair_down_ms = 0.45f;  // [P2]

    // Wheelchair parameters
    float32 wheelchair_width_m = 0.70f;
    float32 wheelchair_length_m = 1.20f;
    float32 wheelchair_speed_level_ms = 0.69f;  // [P2]
    float32 wheelchair_speed_stair_down_ms = 0.21f;  // [P2]
};

// =============================================================================
// Pre-Movement Parameters
// =============================================================================

struct PreMovementParams {
    // Recognition time (t_rec) - seconds
    // Lognormal distribution: median and sigma
    struct OccupancyTiming {
        float32 rec_median_s = 60.0f;  // Recognition median
        float32 rec_sigma_ln = 0.6f;    // Lognormal sigma
        float32 res_median_s = 30.0f;    // Response median
        float32 res_sigma_ln = 0.5f;    // Response sigma
    };

    std::unordered_map<std::string, OccupancyTiming> occupancy_timings;

    // Default values
    float32 rec_median_default_s = 60.0f;  // [P2]
    float32 rec_sigma_default_ln = 0.6f;  // [P2]
    float32 res_median_default_s = 30.0f;  // [P2]
    float32 res_sigma_default_ln = 0.5f;  // [P2]
};

// =============================================================================
// Sleeping Occupant Parameters
// =============================================================================

struct SleepingParams {
    // Arousal model: signal × population × BAC
    struct ArousalEntry {
        float32 alarm_db = 60.0f;
        float32 arousal_probability = 0.5f;  // [P2]
        float32 time_to_wake_median_s = 120.0f;  // [P2]
    };

    // Alarm levels
    float32 alarm_silent_db = 0.0f;
    float32 alarm_quiet_db = 40.0f;  // [P2]
    float32 alarm_loud_db = 60.0f;  // [P2]
    float32 alarm_very_loud_db = 80.0f;  // [P2]

    // BAC thresholds
    float32 bac_sober = 0.0f;
    float32 bac_impaired = 0.05f;  // [P2]
    float32 bac_heavy = 0.15f;  // [P2]
};

// =============================================================================
// Notification Parameters
// =============================================================================

struct NotificationParams {
    // Staff-mediated delays
    float32 staff_delay_min_s = 30.0f;  // [P2]
    float32 staff_delay_max_s = 180.0f;  // [P2]

    // Voice vs tone alarm
    float32 voice_advantage_s = 30.0f;  // [P2]

    // Failsafe times
    float32 timeout_announcement_s = 60.0f;  // [P2]
    float32 timeout_evacuation_s = 300.0f;  // [P2]
};

// =============================================================================
// ORCA Parameters (Uncalibrated - P3)
// =============================================================================

struct ORCAParams {
    // Phase 3: Calibrate against V1 (fundamental diagram)
    // Currently all P3 (engineering judgment)

    // Time horizon (seconds)
    float32 tau_agent_s = 2.5f;
    float32 tau_obstacle_s = 2.0f;

    // Neighbor query
    uint32 max_neighbors = 12;
    float32 neighbor_query_cap_m = 10.0f;

    // LP failure policy
    std::string lp_failure_policy = "coast";

    // Wall handling
    std::string wall_method = "static_halfplanes";

    // Narrow portal guard
    float32 min_modeled_width_m = 0.8f;
};

// =============================================================================
// Contact Force Parameters (Uncalibrated - P3)
// =============================================================================

struct ContactParams {
    // Phase 3: Calibrate against V2 (high density)
    // Currently all P3 (engineering judgment)

    // Force constants
    float32 stiffness_k = 120000.0f;  // N/m [P3]
    float32 damping_c = 1000.0f;  // N·s/m [P3]

    // Time step constraint (D-01 correction)
    // dt < 2m/(κ·δ)
    float32 max_force_n = 1000.0f;
    float32 friction_coefficient = 0.3f;
};

// =============================================================================
// Impatience Parameters (Uncalibrated - P3)
// =============================================================================

struct ImpatienceParams {
    // ORCA-to-contact bridge mechanism
    // Phase 3: Calibrate

    float32 impatience_threshold_s = 30.0f;  // [P3]
    float32 impatience_rate_per_s = 0.1f;  // [P3]
};

// =============================================================================
// Parameter Set (Complete)
// =============================================================================

struct ParamSet {
    SFPEParams sfpe;
    WeidmannParams weidmann;
    ProfileParams profiles;
    PreMovementParams premovement;
    SleepingParams sleeping;
    NotificationParams notification;
    ORCAParams orca;
    ContactParams contact;
    ImpatienceParams impatience;

    // Version info
    uint32 schema_version = 1;
    std::string spec_version = "1.0";
    std::string params_version;
};

// =============================================================================
// Parameter Loading
// =============================================================================

// Load all parameters from the params/ directory
ParamSet load_parameters(const std::string& params_dir);

// Validate parameter consistency
void validate_parameters(const ParamSet& params);

// Build provenance census for reporting
void build_provenance_census(ParamSet& params, const std::string& params_dir);

// =============================================================================
// Parameter Access
// =============================================================================

// Get SFPE speed at given density
inline float32 sfpe_speed(const SFPEParams& p, float32 density) {
    float32 speed = p.k_corridor_ms * (1.0f - p.a_m2_per_person * density);
    return std::max(0.0f, std::min(speed, p.k_corridor_ms));
}

// Get Weidmann speed at given density
inline float32 weidmann_speed(const WeidmannParams& p, float32 density) {
    float32 v = p.v0_ref_ms * expf(-p.beta_per_m * (density / p.density_jam_pm2));
    return std::max(0.0f, v);
}

// Get effective width
inline float32 effective_width(float32 clear_width, float32 boundary_layer) {
    return std::max(0.0f, clear_width - 2.0f * boundary_layer);
}

}  // namespace params
}  // namespace evacsim
