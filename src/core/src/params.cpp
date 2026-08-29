// =============================================================================
// EVAC-SIM: Parameters Implementation
// =============================================================================

#include "core/params.hpp"
#include "core/logging.hpp"
#include <toml++/toml.hpp>
#include <filesystem>

namespace evacsim {
namespace params {

ParamSet load_parameters(const std::string& params_dir) {
    ParamSet params;
    namespace fs = std::filesystem;
    fs::path dir(params_dir);

    if (!fs::exists(dir)) {
        LOG_WARN("Parameter directory not found: {}, using defaults", params_dir);
        return params;
    }

    LOG_INFO("Loading parameters from: {}", params_dir);

    // Load sfpe.toml
    {
        auto path = dir / "sfpe.toml";
        if (fs::exists(path)) {
            LOG_DEBUG("Loading: {}", path.string());
            try {
                auto tbl = toml::parse_file(path.string());
                
                // Global constants
                if (auto c = tbl.get_as<toml::table>("constants")) {
                    params.sfpe.a_m2_per_person = c->get_as<float>("a_m2_per_person").value_or(0.266f);
                    params.sfpe.density_unimpeded_pm2 = c->get_as<float>("density_unimpeded_pm2").value_or(0.54f);
                    params.sfpe.density_jam_pm2 = c->get_as<float>("density_jam_pm2").value_or(3.76f);
                    params.sfpe.density_max_flow_pm2 = c->get_as<float>("density_max_flow_pm2").value_or(1.88f);
                }
            } catch (const toml::parse_error& e) {
                LOG_ERROR("Failed to parse sfpe.toml: {}", e.what());
            }
        }
    }

    // Load weidmann.toml
    {
        auto path = dir / "weidmann.toml";
        if (fs::exists(path)) {
            LOG_DEBUG("Loading: {}", path.string());
            try {
                auto tbl = toml::parse_file(path.string());
                
                if (auto r = tbl.get_as<toml::table>("relation")) {
                    params.weidmann.v0_ref_ms = r->get_as<float>("v0_ref_ms").value_or(1.34f);
                    params.weidmann.beta_per_m = r->get_as<float>("beta_per_m").value_or(1.913f);
                    params.weidmann.density_jam_pm2 = r->get_as<float>("density_jam_pm2").value_or(5.4f);
                }
            } catch (const toml::parse_error& e) {
                LOG_ERROR("Failed to parse weidmann.toml: {}", e.what());
            }
        }
    }

    // Load other TOML files as needed...

    LOG_INFO("Parameters loaded successfully");
    return params;
}

void validate_parameters(const ParamSet& params) {
    // Validate SFPE parameters
    if (params.sfpe.a_m2_per_person <= 0) {
        LOG_ERROR("SFPE a_m2_per_person must be positive");
    }
    if (params.sfpe.density_jam_pm2 != 1.0f / params.sfpe.a_m2_per_person) {
        LOG_WARN("SFPE density_jam_pm2 should equal 1/a_m2_per_person");
    }

    // Validate Weidmann parameters
    if (params.weidmann.v0_ref_ms <= 0) {
        LOG_ERROR("Weidmann v0_ref_ms must be positive");
    }
    if (params.weidmann.density_jam_pm2 <= 0) {
        LOG_ERROR("Weidmann density_jam_pm2 must be positive");
    }

    LOG_INFO("Parameter validation complete");
}

void build_provenance_census(ParamSet& params, const std::string& params_dir) {
    // Phase 1: Parse provenance comments from TOML files
    // This will be expanded in future phases
    LOG_DEBUG("Building provenance census for: {}", params_dir);
}

}  // namespace params
}  // namespace evacsim
