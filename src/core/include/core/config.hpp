// =============================================================================
// EVAC-SIM: Configuration System
// =============================================================================
//
// Configuration loading from TOML files. All configuration is validated
// and has sensible defaults.
//
// The configuration system follows these principles:
//   1. No hardcoded physics constants - all come from params/*.toml
//   2. All values have provenance tags (P1/P2/P3)
//   3. Configuration can be overridden via CLI arguments
//   4. All configuration is validated at load time
//
// =============================================================================

#pragma once

#include "types.hpp"
#include "errors.hpp"
#include <string>
#include <optional>
#include <filesystem>

namespace evacsim {
namespace config {

// =============================================================================
// Configuration Sections
// =============================================================================

struct SimulationConfig {
    // Random seed (for determinism)
    uint64 random_seed = 0x123456789ABCDEF0ULL;

    // Time step (fixed for determinism)
    float32 dt = 1.0f / 60.0f;  // 60 FPS

    // Simulation limits
    uint32 max_agents = 10000;
    uint32 max_steps = 100000;

    // Output
    std::string output_dir = "./output";
    bool save_trajectory = false;
    bool save_metrics = true;
};

struct ViewerConfig {
    bool enabled = false;
    uint32 target_fps = 60;
    bool show_density_heatmap = true;
    bool show_flow_vectors = false;
    float32 camera_zoom = 1.0f;
};

struct LoggingConfig {
    std::string level = "info";
    std::string file = "evacsim.log";
    bool flush_on_error = true;
};

struct PerformanceConfig {
    uint32 num_threads = 0;  // 0 = auto-detect
    bool use_simd = true;
    bool use_gpu = false;  // Phase 7
};

struct DeterminismConfig {
    // Philox RNG key derivation
    bool use_per_agent_streams = true;

    // FP precision
    bool fp_contract_off = true;
    bool no_fast_math = true;
};

// =============================================================================
// Main Configuration
// =============================================================================

struct Config {
    std::string version = "1.0.0";

    SimulationConfig simulation;
    ViewerConfig viewer;
    LoggingConfig logging;
    PerformanceConfig performance;
    DeterminismConfig determinism;

    // Paths
    std::string params_dir = "params";
    std::string building_file = "";

    // Mode
    SimMode mode = SimMode::HYDRAULIC;
};

// =============================================================================
// Configuration Manager
// =============================================================================

class ConfigManager {
public:
    ConfigManager() = default;

    // Load configuration from file
    Result<Config> load(const std::string& filename);

    // Load from default locations
    Result<Config> load_default();

    // Get the current configuration
    const Config& get() const { return config_; }

    // Get default configuration
    Config get_default() const;

    // Override specific values
    void set_seed(uint64 seed) { config_.simulation.random_seed = seed; }
    void set_mode(SimMode mode) { config_.mode = mode; }
    void set_params_dir(const std::string& dir) { config_.params_dir = dir; }

    // Validation
    Result<void> validate() const;
    void print(const Config& config) const;

private:
    Config config_;
};

// =============================================================================
// CLI Argument Parsing
// =============================================================================

struct CLIArgs {
    std::optional<std::string> config_file;
    std::optional<uint64> seed;
    std::optional<std::string> building_file;
    std::optional<std::string> output_dir;
    std::optional<std::string> mode;
    std::optional<std::string> log_level;
    bool help = false;
    bool version = false;
};

// Parse command-line arguments
CLIArgs parse_args(int argc, char* argv[]);

// Print usage information
void print_usage(const char* program_name);

}  // namespace config
}  // namespace evacsim
