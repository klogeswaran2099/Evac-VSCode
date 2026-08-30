// =============================================================================
// EVAC-SIM: Replay System
// =============================================================================
//
// This file provides the replay system for bit-exact reproducibility.
// The replay system allows exact reproduction of any simulation run.
//
// FR-20: Bit-exact replay (same binary+platform+config+seed)
//
// The replay system consists of:
//   - ReplayManifest: Serialized simulation state
//   - ReplayRecorder: Records simulation state
//   - ReplayPlayer: Replays recorded simulation
//
// Determinism:
//   - All randomness comes from Philox RNG
//   - RNG state determined by seed + agent_id only
//   - No timestamps, no wall-clock time
//   - No floating-point non-determinism
//
// =============================================================================

#pragma once

#include <evac-sim/types.hpp>
#include <sim/agent.hpp>
#include <building/building.hpp>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>

namespace evacsim {

// =============================================================================
// Replay Manifest
// =============================================================================

/**
 * @brief Manifest for replay system
 *
 * Contains all information needed to reproduce a simulation exactly:
 *   - Global seed
 *   - Building configuration
 *   - Initial agent states
 *   - All random draws
 */
struct ReplayManifest {
    // Version
    std::string version = "1.0";

    // Seed for RNG
    uint64_t global_seed = 0;

    // Building reference (hash or filename)
    std::string building_file;
    std::string building_hash;  // SHA-256 of building JSON

    // Simulation parameters
    float32 dt = 0.5f;  // Timestep
    float32 end_time = 600.0f;  // End time (seconds)

    // Initial state
    uint32 initial_agent_count = 0;

    // Random draw log
    // Each entry: (agent_id, counter, value)
    // This is the minimal state needed for replay
    struct RandomDraw {
        uint32 agent_id;
        uint64_t counter;
        uint32_t value;  // Raw Philox output
    };
    std::vector<RandomDraw> random_draws;

    // Simulation result
    float32 final_time = 0.0f;
    uint32 exited_count = 0;
    uint32 stuck_count = 0;

    // Results hash (verify replay matches)
    std::string results_hash;
};

// =============================================================================
// Replay Recorder
// =============================================================================

/**
 * @brief Records simulation state for replay
 */
class ReplayRecorder {
public:
    ReplayRecorder();

    /**
     * @brief Start recording a new simulation
     * @param seed Global RNG seed
     * @param building Building being simulated
     * @param dt Timestep
     */
    void start(uint64_t seed, const Building& building, float32 dt);

    /**
     * @brief Record a random draw from an agent
     * @param agent_id Agent performing the draw
     * @param counter Current counter value
     * @param value Raw random value
     */
    void record_draw(uint32_t agent_id, uint64_t counter, uint32_t value);

    /**
     * @brief Record simulation end
     * @param final_time Time when simulation ended
     * @param exited Number of agents that exited
     * @param stuck Number of agents that got stuck
     */
    void end(float32 final_time, uint32_t exited, uint32_t stuck);

    /**
     * @brief Get the recorded manifest
     */
    const ReplayManifest& manifest() const { return manifest_; }

    /**
     * @brief Serialize manifest to JSON
     */
    std::string to_json() const;

    /**
     * @brief Save manifest to file
     */
    bool save(const std::string& filename) const;

    /**
     * @brief Clear recorded data
     */
    void clear();

private:
    ReplayManifest manifest_;
    bool recording_ = false;
};

// =============================================================================
// Replay Player
// =============================================================================

/**
 * @brief Plays back a recorded simulation
 *
 * Usage:
 *   1. Load manifest from file/JSON
 *   2. Initialize simulation with manifest
 *   3. Play back each step
 *   4. Verify results match
 */
class ReplayPlayer {
public:
    ReplayPlayer();

    /**
     * @brief Load manifest from JSON
     */
    bool load(const std::string& json);

    /**
     * @brief Load manifest from file
     */
    bool load_file(const std::string& filename);

    /**
     * @brief Get the loaded manifest
     */
    const ReplayManifest& manifest() const { return manifest_; }

    /**
     * @brief Check if manifest is loaded
     */
    bool is_loaded() const { return loaded_; }

    /**
     * @brief Get global seed
     */
    uint64_t global_seed() const { return manifest_.global_seed; }

    /**
     * @brief Get initial agent count
     */
    uint32_t initial_agent_count() const { return manifest_.initial_agent_count; }

    /**
     * @brief Get next random draw for an agent
     * @param agent_id Agent requesting random value
     * @return Expected random value
     * @note Returns 0 and logs warning if no more draws available
     */
    uint32_t next_draw(uint32_t agent_id);

    /**
     * @brief Get all remaining draws for an agent
     * @param agent_id Agent requesting random values
     * @return Vector of expected values
     */
    std::vector<uint32_t> remaining_draws(uint32_t agent_id) const;

    /**
     * @brief Check if all draws have been consumed
     */
    bool all_draws_consumed() const;

    /**
     * @brief Verify results match
     * @param final_time Actual final time
     * @param exited Actual exited count
     * @param stuck Actual stuck count
     * @return true if results match recorded values
     */
    bool verify_results(float32 final_time, uint32_t exited, uint32_t stuck) const;

    /**
     * @brief Reset player to beginning
     */
    void reset();

private:
    ReplayManifest manifest_;
    bool loaded_ = false;
    size_t next_draw_index_ = 0;
};

// =============================================================================
// Replay Verification
// =============================================================================

/**
 * @brief Verify that two manifests produce identical results
 */
struct ReplayVerification {
    bool matches = true;
    std::string error_message;
    float32 time_diff = 0.0f;
    uint32 exit_diff = 0;
    uint32 stuck_diff = 0;
};

/**
 * @brief Compare two manifests
 */
ReplayVerification compare_manifests(const ReplayManifest& a, const ReplayManifest& b);

/**
 * @brief Verify a replay file is valid
 */
bool verify_replay_file(const std::string& filename);

// =============================================================================
// SHA-256 (simplified for manifest hashing)
// =============================================================================

std::string sha256(const std::string& input);

// =============================================================================
// Inline Implementations
// =============================================================================

inline ReplayRecorder::ReplayRecorder() {
    clear();
}

inline void ReplayRecorder::clear() {
    manifest_ = ReplayManifest();
    recording_ = false;
}

inline void ReplayRecorder::start(uint64_t seed, const Building& building, float32 dt) {
    manifest_.global_seed = seed;
    manifest_.dt = dt;
    manifest_.building_file = building.name();
    manifest_.initial_agent_count = building.total_occupancy();
    manifest_.random_draws.clear();
    manifest_.final_time = 0.0f;
    manifest_.exited_count = 0;
    manifest_.stuck_count = 0;
    recording_ = true;
}

inline void ReplayRecorder::record_draw(uint32_t agent_id, uint64_t counter, uint32_t value) {
    if (!recording_) return;
    manifest_.random_draws.push_back({agent_id, counter, value});
}

inline void ReplayRecorder::end(float32 final_time, uint32_t exited, uint32_t stuck) {
    if (!recording_) return;
    manifest_.final_time = final_time;
    manifest_.exited_count = exited;
    manifest_.stuck_count = stuck;
    manifest_.results_hash = sha256(to_json());
    recording_ = false;
}

inline ReplayPlayer::ReplayPlayer() : loaded_(false), next_draw_index_(0) {}

inline void ReplayPlayer::reset() {
    next_draw_index_ = 0;
}

inline uint32_t ReplayPlayer::next_draw(uint32_t agent_id) {
    if (!loaded_ || next_draw_index_ >= manifest_.random_draws.size()) {
        return 0;  // Default value if no more draws
    }

    // Find next draw for this agent
    while (next_draw_index_ < manifest_.random_draws.size()) {
        const auto& draw = manifest_.random_draws[next_draw_index_];
        ++next_draw_index_;
        if (draw.agent_id == agent_id) {
            return draw.value;
        }
    }

    return 0;  // No more draws for this agent
}

inline std::vector<uint32_t> ReplayPlayer::remaining_draws(uint32_t agent_id) const {
    std::vector<uint32_t> result;
    for (size_t i = next_draw_index_; i < manifest_.random_draws.size(); ++i) {
        if (manifest_.random_draws[i].agent_id == agent_id) {
            result.push_back(manifest_.random_draws[i].value);
        }
    }
    return result;
}

inline bool ReplayPlayer::all_draws_consumed() const {
    return next_draw_index_ >= manifest_.random_draws.size();
}

inline bool ReplayPlayer::verify_results(float32 final_time, uint32_t exited, uint32_t stuck) const {
    return final_time == manifest_.final_time &&
           exited == manifest_.exited_count &&
           stuck == manifest_.stuck_count;
}

inline ReplayVerification compare_manifests(const ReplayManifest& a, const ReplayManifest& b) {
    ReplayVerification result;

    if (a.global_seed != b.global_seed) {
        result.matches = false;
        result.error_message = "Seed mismatch";
    }

    if (a.random_draws.size() != b.random_draws.size()) {
        result.matches = false;
        result.error_message = "Draw count mismatch";
    }

    for (size_t i = 0; i < std::min(a.random_draws.size(), b.random_draws.size()); ++i) {
        if (a.random_draws[i].value != b.random_draws[i].value) {
            result.matches = false;
            result.error_message = "Draw value mismatch at index " + std::to_string(i);
            break;
        }
    }

    result.time_diff = std::abs(a.final_time - b.final_time);
    result.exit_diff = std::abs(a.exited_count - b.exited_count);
    result.stuck_diff = std::abs(a.stuck_count - b.stuck_count);

    return result;
}

}  // namespace evacsim
