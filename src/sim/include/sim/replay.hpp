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
};

// =============================================================================
// Replay Frame
// =============================================================================

struct ReplayFrame {
    uint64_t timestamp_ns = 0;
    std::vector<uint8_t> agent_states;
};

// =============================================================================
// Replay Writer
// =============================================================================

class ReplayWriter {
public:
    ReplayWriter() = default;
    ~ReplayWriter() = default;
    
    bool open(const std::string& filename);
    void close();
    bool write_frame(const ReplayFrame& frame);
    bool finalize();
    
private:
    std::string filename_;
    bool open_ = false;
};

// =============================================================================
// Replay Reader
// =============================================================================

class ReplayReader {
public:
    ReplayReader() = default;
    ~ReplayReader() = default;
    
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

} // namespace evacsim
