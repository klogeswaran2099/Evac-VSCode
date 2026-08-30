// =============================================================================
// EVAC-SIM: Replay System
// =============================================================================
//
// Minimal stub for Phase 1 compilation.
// Full replay system in Phase 1 (SPEC.md §12).
//
// =============================================================================

#pragma once

#include <vector>
#include <cstdint>
#include <string>
#include <fstream>

namespace evacsim {

// =============================================================================
// Replay Manifest
// =============================================================================

struct ReplayManifest {
    uint64_t seed = 0;
    std::string building_hash;
    std::string params_hash;
    size_t frame_count = 0;
    std::string version;
    
    // Additional fields expected by tests
    uint64_t global_seed = 0;
    uint64_t final_time = 0;
    size_t exited_count = 0;
    size_t stuck_count = 0;
    std::vector<uint8_t> random_draws;
};

// =============================================================================
// Replay Frame
// =============================================================================

struct ReplayFrame {
    uint64_t timestamp_ns = 0;
    std::vector<uint8_t> agent_states;
};

// =============================================================================
// Replay Writer (Recorder)
// =============================================================================

class ReplayRecorder {
public:
    ReplayRecorder() = default;
    ~ReplayRecorder() = default;
    
    bool open(const std::string& filename);
    void close();
    bool write_frame(const ReplayFrame& frame);
    bool finalize();
    
private:
    std::string filename_;
    std::ofstream file_;
    bool open_ = false;
};

// Alias for compatibility
using ReplayWriter = ReplayRecorder;

// =============================================================================
// Replay Reader (Player)
// =============================================================================

class ReplayPlayer {
public:
    ReplayPlayer() = default;
    ~ReplayPlayer() = default;
    
    bool open(const std::string& filename);
    void close();
    bool read_frame(ReplayFrame& frame);
    ReplayManifest manifest() const { return manifest_; }
    
private:
    std::string filename_;
    std::ifstream file_;
    ReplayManifest manifest_;
    bool open_ = false;
};

// Alias for compatibility
using ReplayReader = ReplayPlayer;

// =============================================================================
// Helper functions
// =============================================================================

inline bool compare_manifests(const ReplayManifest& a, const ReplayManifest& b) {
    return a.seed == b.seed && 
           a.frame_count == b.frame_count &&
           a.exited_count == b.exited_count &&
           a.stuck_count == b.stuck_count;
}

std::string sha256(const std::string& input);

} // namespace evacsim
