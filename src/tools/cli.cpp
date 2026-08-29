// =============================================================================
// EVAC-SIM: Command-Line Interface
// =============================================================================
//
// Phase 0: Core infrastructure only
// Phase 1+: Full simulation modes
//
// =============================================================================

#include "core/logging.hpp"
#include "core/config.hpp"
#include "core/philox.hpp"
#include "core/params.hpp"
#include <iostream>
#include <string>

using namespace evacsim;
using namespace evacsim::config;
using namespace evacsim::log;
using namespace evacsim::determinism;

void print_version() {
    std::cout << "EVAC-SIM Version 1.0.0\n";
    std::cout << "Phase 0: Foundations\n";
    std::cout << "C++17 | CMake | spdlog | Catch2 | toml++\n";
}

void print_status() {
    std::cout << "\n========================================\n";
    std::cout << "EVAC-SIM Core Status\n";
    std::cout << "========================================\n";
    std::cout << "Phases 1-9: See Implementation Plan (SPEC.md §16)\n";
    std::cout << "\nCurrent Status:\n";
    std::cout << "  [OK] Core types (types.hpp)\n";
    std::cout << "  [OK] Error handling (errors.hpp)\n";
    std::cout << "  [OK] Logging (logging.hpp + spdlog)\n";
    std::cout << "  [OK] Configuration (config.hpp)\n";
    std::cout << "  [OK] Parameters (params.hpp)\n";
    std::cout << "  [OK] Philox RNG (philox.hpp)\n";
    std::cout << "\nPending Implementation:\n";
    std::cout << "  [  ] Building model (Phase 1)\n";
    std::cout << "  [  ] Hydraulic engine (Phase 2)\n";
    std::cout << "  [  ] Steering engine (Phase 3)\n";
    std::cout << "  [  ] Viewer (Phase 6)\n";
    std::cout << "  [  ] CUDA support (Phase 7)\n";
    std::cout << "========================================\n";
}

int main(int argc, char* argv[]) {
    // Parse arguments
    CLIArgs args = parse_args(argc, argv);

    // Handle --help
    if (args.help) {
        print_usage(argv[0]);
        return 0;
    }

    // Handle --version
    if (args.version) {
        print_version();
        return 0;
    }

    // Initialize logging
    std::string log_level = args.log_level.value_or("info");
    initialize(log_level);

    LOG_INFO("EVAC-SIM Starting...");
    LOG_INFO("Version: 1.0.0 | Phase 0: Foundations");

    // Print status
    print_status();

    // Load configuration
    ConfigManager config_manager;
    Config config;

    if (args.config_file.has_value()) {
        LOG_INFO("Loading config from: {}", args.config_file.value());
        auto result = config_manager.load(args.config_file.value());
        if (result.success) {
            config = result.value;
        } else {
            LOG_WARN("Config load failed: {}, using defaults", result.error_message);
            config = config_manager.get_default();
        }
    } else {
        LOG_INFO("No config file specified, using defaults");
        config = config_manager.get_default();
    }

    // Override from CLI
    if (args.seed.has_value()) {
        config_manager.set_seed(args.seed.value());
        LOG_INFO("Seed overridden: 0x{:016X}", args.seed.value());
    }
    if (args.output_dir.has_value()) {
        config.simulation.output_dir = args.output_dir.value();
    }

    // Validate
    auto validation = config_manager.validate();
    if (!validation.success) {
        LOG_ERROR("Configuration validation failed: {}", validation.error_message);
        return 1;
    }

    // Print config
    config_manager.print(config);

    // Initialize deterministic RNG
    initialize_global_rng(config.simulation.random_seed);
    LOG_INFO("Philox4x32-10 RNG initialized with seed: 0x{:016X}", 
             config.simulation.random_seed);

    // Test the RNG
    LOG_INFO("Testing RNG determinism...");
    {
        auto& rng = get_global_rng();
        float r1 = rng.uniformf();
        float r2 = rng.uniformf();
        
        // Save state
        auto rng2 = rng;
        rng2.set_counter(rng.counter());

        // Reset and repeat
        float r1_check = rng2.uniformf();
        float r2_check = rng2.uniformf();

        if (r1 == r1_check && r2 == r2_check) {
            LOG_INFO("  [PASS] Determinism verified");
        } else {
            LOG_ERROR("  [FAIL] Determinism check failed!");
            return 1;
        }
    }

    // Load parameters if available
    LOG_INFO("Loading parameters from: {}", config.params_dir);
    auto loaded_params = params::load_parameters(config.params_dir);
    params::validate_parameters(loaded_params);

    // Phase 0 complete message
    LOG_INFO("========================================");
    LOG_INFO("Phase 0: Foundations - COMPLETE");
    LOG_INFO("========================================");
    LOG_INFO("Next: Implement Phase 1 (Core infrastructure)");
    LOG_INFO("See SPEC.md §16 for full implementation plan");

    shutdown();
    return 0;
}
