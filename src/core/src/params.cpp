// =============================================================================
// EVAC-SIM: Parameters Implementation
// =============================================================================

#include "core/params.hpp"
#include <spdlog/spdlog.h>
#include <toml++/toml.hpp>
#include <filesystem>

namespace evacsim {
namespace params {

ParamSet load_parameters(const std::string& params_dir) {
    ParamSet params;
    namespace fs = std::filesystem;
    fs::path dir(params_dir);

    if (!fs::exists(dir)) {
        spdlog::warn("Parameter directory not found: {}, using defaults", params_dir);
        return params;
    }

    spdlog::info("Loading parameters from: {}", params_dir);

    // Load sfpe.toml
    {
        auto path = dir / "sfpe.toml";
        if (fs::exists(path)) {
            spdlog::debug("Loading: {}", path.string());
            try {
                auto tbl = toml::parse_file(path.string());
                
                // Global constants
                if (auto c = tbl["constants"].as_table()) {
                    if (auto val = c->get("a_m2_per_person")) {
                        params.sfpe.a_m2_per_person = static_cast<float>(val->as_floating_point()->get());
                    }
                    if (auto val = c->get("density_unimpeded_pm2")) {
                        params.sfpe.density_unimpeded_pm2 = static_cast<float>(val->as_floating_point()->get());
                    }
                    if (auto val = c->get("density_jam_pm2")) {
                        params.sfpe.density_jam_pm2 = static_cast<float>(val->as_floating_point()->get());
                    }
                    if (auto val = c->get("density_max_flow_pm2")) {
                        params.sfpe.density_max_flow_pm2 = static_cast<float>(val->as_floating_point()->get());
                    }
                }
            } catch (const toml::parse_error& e) {
                spdlog::error("Failed to parse sfpe.toml: {}", e.what());
            }
        }
    }

    // Load weidmann.toml
    {
        auto path = dir / "weidmann.toml";
        if (fs::exists(path)) {
            spdlog::debug("Loading: {}", path.string());
            try {
                auto tbl = toml::parse_file(path.string());
                
                if (auto r = tbl["relation"].as_table()) {
                    if (auto val = r->get("v0_ref_ms")) {
                        params.weidmann.v0_ref_ms = static_cast<float>(val->as_floating_point()->get());
                    }
                    if (auto val = r->get("beta_per_m")) {
                        params.weidmann.beta_per_m = static_cast<float>(val->as_floating_point()->get());
                    }
                    if (auto val = r->get("density_jam_pm2")) {
                        params.weidmann.density_jam_pm2 = static_cast<float>(val->as_floating_point()->get());
                    }
                }
            } catch (const toml::parse_error& e) {
                spdlog::error("Failed to parse weidmann.toml: {}", e.what());
            }
        }
    }

    spdlog::info("Parameters loaded successfully");
    return params;
}

void validate_parameters(const ParamSet& params) {
    // Validate SFPE parameters
    if (params.sfpe.a_m2_per_person <= 0) {
        spdlog::error("SFPE a_m2_per_person must be positive");
    }
    if (params.sfpe.density_jam_pm2 != 1.0f / params.sfpe.a_m2_per_person) {
        spdlog::warn("SFPE density_jam_pm2 should equal 1/a_m2_per_person");
    }

    // Validate Weidmann parameters
    if (params.weidmann.v0_ref_ms <= 0) {
        spdlog::error("Weidmann v0_ref_ms must be positive");
    }
    if (params.weidmann.density_jam_pm2 <= 0) {
        spdlog::error("Weidmann density_jam_pm2 must be positive");
    }

    spdlog::info("Parameter validation complete");
    (void)params; // Suppress unused parameter warning
}

void build_provenance_census(ParamSet& /*params*/, const std::string& params_dir) {
    // Phase 1: Parse provenance comments from TOML files
    // This will be expanded in future phases
    spdlog::debug("Building provenance census for: {}", params_dir);
}

}  // namespace params
}  // namespace evacsim
