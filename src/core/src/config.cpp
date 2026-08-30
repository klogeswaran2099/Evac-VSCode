// =============================================================================
// EVAC-SIM: Configuration Implementation
// =============================================================================

#include "core/config.hpp"
#include "core/types.hpp"
#include <toml++/toml.hpp>
#include <iostream>
#include <filesystem>

namespace evacsim {
namespace config {

Result<Config> ConfigManager::load(const std::string& filename) {
    try {
        auto tbl = toml::parse_file(filename);

        // Load simulation config
        if (auto sim = tbl.get_as<toml::table>("simulation")) {
            if (auto seed = sim->get_as<int64_t>("random_seed")) {
                config_.simulation.random_seed = static_cast<uint64_t>(seed.value());
            }
            if (auto dt = sim->get_as<double>("dt")) {
                config_.simulation.dt = static_cast<float32>(dt.value());
            }
            if (auto max_agents = sim->get_as<int64_t>("max_agents")) {
                config_.simulation.max_agents = static_cast<uint32_t>(max_agents.value());
            }
            if (auto output = sim->get_as<std::string>("output_dir")) {
                config_.simulation.output_dir = std::string(output.value());
            }
        }

        // Load mode
        if (auto mode = tbl.get_as<std::string>("mode")) {
            std::string mode_str(mode.value());
            if (mode_str == "hydraulic") {
                config_.mode = SimMode::HYDRAULIC;
            } else if (mode_str == "steering") {
                config_.mode = SimMode::STEERING;
            }
        }

        return {true, config_, ""};
    } catch (const toml::parse_error& e) {
        return {false, {}, "Parse error: " + std::string(e.what())};
    }
}

Config ConfigManager::get_default() const {
    return Config{};
}

Result<void> ConfigManager::validate() const {
    if (config_.simulation.dt <= 0) {
        return {false, "dt must be positive"};
    }
    if (config_.simulation.max_agents == 0) {
        return {false, "max_agents must be positive"};
    }
    return {true, ""};
}

void ConfigManager::print(const Config& config) const {
    std::cout << "Configuration:\n";
    std::cout << "  Version: " << config.version << "\n";
    std::cout << "  Mode: " << (config.mode == SimMode::HYDRAULIC ? "Hydraulic" : "Steering") << "\n";
    std::cout << "  Seed: 0x" << std::hex << config.simulation.random_seed << std::dec << "\n";
    std::cout << "  dt: " << config.simulation.dt << " seconds\n";
    std::cout << "  Max agents: " << config.simulation.max_agents << "\n";
    std::cout << "  Output dir: " << config.simulation.output_dir << "\n";
}

// =============================================================================
// CLI Argument Parsing
// =============================================================================

CLIArgs parse_args(int argc, char* argv[]) {
    CLIArgs args;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-c" || arg == "--config") {
            if (i + 1 < argc) {
                args.config_file = argv[++i];
            }
        } else if (arg == "-s" || arg == "--seed") {
            if (i + 1 < argc) {
                args.seed = std::stoull(argv[++i]);
            }
        } else if (arg == "-b" || arg == "--building") {
            if (i + 1 < argc) {
                args.building_file = argv[++i];
            }
        } else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                args.output_dir = argv[++i];
            }
        } else if (arg == "-m" || arg == "--mode") {
            if (i + 1 < argc) {
                args.mode = argv[++i];
            }
        } else if (arg == "-l" || arg == "--log") {
            if (i + 1 < argc) {
                args.log_level = argv[++i];
            }
        } else if (arg == "-h" || arg == "--help") {
            args.help = true;
        } else if (arg == "-v" || arg == "--version") {
            args.version = true;
        }
    }

    return args;
}

void print_usage(const char* program_name) {
    std::cout << "EVAC-SIM: Building Evacuation Simulator\n";
    std::cout << "Version 1.0.0 | Phase 0: Foundations\n\n";
    std::cout << "Usage: " << program_name << " [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -c, --config <file>    Configuration file (default: config.toml)\n";
    std::cout << "  -s, --seed <seed>       Random seed (overrides config)\n";
    std::cout << "  -b, --building <file>   Building JSON file\n";
    std::cout << "  -o, --output <dir>     Output directory (default: ./output)\n";
    std::cout << "  -m, --mode <mode>       Simulation mode: hydraulic|steering\n";
    std::cout << "  -l, --log <level>       Log level: trace|debug|info|warn|error\n";
    std::cout << "  -v, --version           Print version\n";
    std::cout << "  -h, --help              Show this help\n";
    std::cout << "\n";
}

}  // namespace config
}  // namespace evacsim
