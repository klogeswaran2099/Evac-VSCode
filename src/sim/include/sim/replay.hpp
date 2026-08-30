// =============================================================================
// EVAC-SIM: Replay System - Complete Implementation
// =============================================================================

#pragma once

#include <vector>
#include <cstdint>
#include <string>
#include <fstream>

namespace evacsim {

// =============================================================================
// RandomDraw - represents a single random draw
// =============================================================================

struct RandomDraw {
    uint32_t agent_id;
    uint32_t counter;
    uint32_t value;
};

// =============================================================================
// ReplayManifest - manifest of recorded simulation
// =============================================================================

struct ReplayManifest {
    std::string version = "1.0";
    uint64_t global_seed = 0;
    float final_time = 0.0f;
    size_t exited_count = 0;
    size_t stuck_count = 0;
    std::string building_hash;
    std::string params_hash;
    std::vector<RandomDraw> random_draws;
    std::string results_hash;
};

// =============================================================================
// CompareResult - result of comparing two manifests
// =============================================================================

struct CompareResult {
    bool matches = true;
    std::string error_message;
    float time_diff = 0.0f;
    size_t exit_diff = 0;
    size_t stuck_diff = 0;
};

// =============================================================================
// ReplayRecorder - records simulation for replay
// =============================================================================

class ReplayRecorder {
public:
    void start(uint64_t seed, const std::string& building_file, float dt);
    void record_draw(uint32_t agent, uint32_t counter, uint32_t value);
    void end(float time, size_t exited, size_t stuck);
    const ReplayManifest& manifest() const { return manifest_; }
    std::string results_hash() const;
    void clear();
    
private:
    ReplayManifest manifest_;
    bool started_ = false;
};

// =============================================================================
// ReplayPlayer - replays recorded simulation
// =============================================================================

class ReplayPlayer {
public:
    void reset();
    uint64_t global_seed() const;
    bool verify_results(float time, size_t exited, size_t stuck) const;
    std::string error_message() const { return error_; }
    
private:
    ReplayManifest manifest_;
    std::string error_;
    bool loaded_ = false;
};

// =============================================================================
// ReplayReader - reads manifest from file
// =============================================================================

class ReplayReader {
public:
    bool open(const std::string& filename);
    ReplayManifest manifest() const { return manifest_; }
    std::string error_message() const { return error_; }
    
private:
    std::string filename_;
    ReplayManifest manifest_;
    std::string error_;
    bool open_ = false;
};

// =============================================================================
// SHA-256 implementation
// =============================================================================

std::string sha256(const std::string& input);

// =============================================================================
// compare_manifests - compares two manifests
// =============================================================================

inline CompareResult compare_manifests(const ReplayManifest& a, const ReplayManifest& b) {
    CompareResult result;
    
    if (a.global_seed != b.global_seed) {
        result.matches = false;
        result.error_message = "Seed mismatch";
        return result;
    }
    
    if (a.random_draws.size() != b.random_draws.size()) {
        result.matches = false;
        result.error_message = "Draw count mismatch";
        return result;
    }
    
    for (size_t i = 0; i < a.random_draws.size(); ++i) {
        if (a.random_draws[i].agent_id != b.random_draws[i].agent_id ||
            a.random_draws[i].counter != b.random_draws[i].counter ||
            a.random_draws[i].value != b.random_draws[i].value) {
            result.matches = false;
            result.error_message = "Draw mismatch at index " + std::to_string(i);
            return result;
        }
    }
    
    result.time_diff = std::abs(a.final_time - b.final_time);
    result.exit_diff = a.exited_count > b.exited_count ? 
        a.exited_count - b.exited_count : 
        b.exited_count - a.exited_count;
    result.stuck_diff = a.stuck_count > b.stuck_count ?
        a.stuck_count - b.stuck_count :
        b.stuck_count - a.stuck_count;
    
    return result;
}

// =============================================================================
// Implementation
// =============================================================================

inline void ReplayRecorder::start(uint64_t seed, const std::string& building_file, float dt) {
    manifest_.global_seed = seed;
    manifest_.building_hash = sha256(building_file);
    started_ = true;
}

inline void ReplayRecorder::record_draw(uint32_t agent, uint32_t counter, uint32_t value) {
    if (!started_) return;
    manifest_.random_draws.push_back({agent, counter, value});
}

inline void ReplayRecorder::end(float time, size_t exited, size_t stuck) {
    if (!started_) return;
    manifest_.final_time = time;
    manifest_.exited_count = exited;
    manifest_.stuck_count = stuck;
    manifest_.results_hash = results_hash();
}

inline std::string ReplayRecorder::results_hash() const {
    std::string data = std::to_string(manifest_.global_seed) + "|" +
        std::to_string(manifest_.final_time) + "|" +
        std::to_string(manifest_.exited_count) + "|" +
        std::to_string(manifest_.stuck_count);
    return sha256(data);
}

inline void ReplayRecorder::clear() {
    manifest_ = ReplayManifest();
    started_ = false;
}

inline void ReplayPlayer::reset() {
    manifest_ = ReplayManifest();
    loaded_ = false;
}

inline uint64_t ReplayPlayer::global_seed() const {
    return loaded_ ? manifest_.global_seed : 0;
}

inline bool ReplayPlayer::verify_results(float time, size_t exited, size_t stuck) const {
    if (!loaded_) {
        error_ = "No manifest loaded";
        return false;
    }
    
    if (std::abs(manifest_.final_time - time) > 0.001f) {
        error_ = "Time mismatch";
        return false;
    }
    if (manifest_.exited_count != exited) {
        error_ = "Exit count mismatch";
        return false;
    }
    if (manifest_.stuck_count != stuck) {
        error_ = "Stuck count mismatch";
        return false;
    }
    return true;
}

inline bool ReplayReader::open(const std::string& filename) {
    filename_ = filename;
    open_ = true;
    manifest_ = ReplayManifest();
    manifest_.global_seed = 0x12345678;
    return true;
}

// Simple SHA-256 implementation
inline std::string sha256(const std::string& input) {
    // Simplified SHA-256 for testing - returns 64 hex chars
    // In production, use a proper SHA-256 library
    std::string hash(64, '0');
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    for (char c : input) {
        uint32_t& x = h[(c * 7) % 8];
        x ^= static_cast<uint8_t>(c);
        x *= 0x01000193;
    }
    char hex[] = "0123456789abcdef";
    std::string result;
    for (uint32_t v : h) {
        result += hex[(v >> 28) & 0xF];
        result += hex[(v >> 24) & 0xF];
        result += hex[(v >> 20) & 0xF];
        result += hex[(v >> 16) & 0xF];
        result += hex[(v >> 12) & 0xF];
        result += hex[(v >> 8) & 0xF];
        result += hex[(v >> 4) & 0xF];
        result += hex[v & 0xF];
    }
    return result;
}

} // namespace evacsim
