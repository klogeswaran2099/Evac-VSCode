// =============================================================================
// EVAC-SIM: Logging Implementation
// =============================================================================

#include "core/logging.hpp"
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sink.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <memory>

namespace evacsim {
namespace log {

// Global logger pointer
static std::shared_ptr<spdlog::logger> g_logger;
static bool g_initialized = false;

// Map our Level to spdlog level
static spdlog::level::level_enum to_spdlog_level(Level level) {
    switch (level) {
        case Level::TRACE:   return spdlog::level::trace;
        case Level::DEBUG:   return spdlog::level::debug;
        case Level::INFO:    return spdlog::level::info;
        case Level::WARN:    return spdlog::level::warn;
        case Level::ERROR:   return spdlog::level::err;
        case Level::CRITICAL: return spdlog::level::critical;
        case Level::OFF:     return spdlog::level::off;
        default:             return spdlog::level::info;
    }
}

void initialize(const LoggerConfig& config) {
    // Create sinks
    std::vector<spdlog::sink_ptr> sinks;

    // Console sink
    if (config.enable_console) {
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console_sink->set_level(to_spdlog_level(config.console_level));
        sinks.push_back(console_sink);
    }

    // File sink
    if (!config.log_file.empty()) {
        try {
            auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(config.log_file, true);
            file_sink->set_level(to_spdlog_level(config.file_level));
            sinks.push_back(file_sink););
        } catch (const spdlog::spdlog_ex& ex) {
            std::cerr << "Failed to create file sink: " << ex.what() << std::endl;
        }
    }

    // Create logger
    g_logger = std::make_shared<spdlog::logger>("evacsim", begin(sinks), end(sinks));
    g_logger->set_level(to_spdlog_level(config.console_level));

    // Flush on error if requested
    if (config.flush_on) {
        g_logger->flush_on(spdlog::level::err);
    }

    // Register as default logger
    spdlog::register_logger(g_logger);
    g_initialized = true;

    // Log startup
    SPDLOG_INFO("EVAC-SIM logging initialized");
    SPDLOG_INFO("Console level: {}", to_string(config.console_level));
    SPDLOG_INFO("File: {}", config.log_file);
}

void initialize(const std::string& level) {
    LoggerConfig config;
    
    if (level == "trace") config.console_level = Level::TRACE;
    else if (level == "debug") config.console_level = Level::DEBUG;
    else if (level == "info") config.console_level = Level::INFO;
    else if (level == "warn") config.console_level = Level::WARN;
    else if (level == "error") config.console_level = Level::ERROR;
    else config.console_level = Level::INFO;

    initialize(config);
}

void shutdown() {
    if (g_initialized) {
        SPDLOG_INFO("EVAC-SIM logging shutting down");
        spdlog::shutdown();
        g_initialized = false;
    }
}

ILogger* get_logger() {
    return nullptr;  // Use spdlog macros instead
}

bool is_initialized() {
    return g_initialized;
}

void log_simulation_start(uint64_t seed, const std::string& mode) {
    SPDLOG_INFO("========================================");
    SPDLOG_INFO("EVAC-SIM Simulation Starting");
    SPDLOG_INFO("Mode: {}", mode);
    SPDLOG_INFO("Seed: 0x{:016X}", seed);
    SPDLOG_INFO("========================================");
}

void log_simulation_end(double elapsed_seconds, size_t agent_count, size_t exit_count) {
    SPDLOG_INFO("========================================");
    SPDLOG_INFO("EVAC-SIM Simulation Complete");
    SPDLOG_INFO("Elapsed: {:.2f} seconds", elapsed_seconds);
    SPDLOG_INFO("Agents: {}", agent_count);
    SPDLOG_INFO("Exits: {}", exit_count);
    SPDLOG_INFO("========================================");
}

void log_params_loaded(const std::string& params_dir, size_t file_count) {
    SPDLOG_INFO("Loaded {} parameter files from: {}", file_count, params_dir);
}

void log_validation_failure(const std::string& check_name, const std::string& details) {
    SPDLOG_ERROR("Validation failed: {}", check_name);
    SPDLOG_ERROR("Details: {}", details);
}

}  // namespace log
}  // namespace evacsim
