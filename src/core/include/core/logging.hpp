// =============================================================================
// EVAC-SIM: Logging System
// =============================================================================
//
// Provides structured logging using spdlog with file and console sinks.
// Log levels follow spdlog conventions: trace, debug, info, warn, error, critical.
//
// Usage:
//   LOG_INFO("Starting simulation with {} agents", agent_count);
//   LOG_ERROR("Failed to load config: {}", error.what());
//
// =============================================================================

#pragma once

#include <spdlog/spdlog.h>
#include <string>
#include <memory>

namespace evacsim {
namespace log {

// =============================================================================
// Log Levels
// =============================================================================

enum class Level : uint8_t {
    TRACE = 0,
    DEBUG = 1,
    INFO = 2,
    WARN = 3,
    ERROR = 4,
    CRITICAL = 5,
    OFF = 6
};

constexpr const char* to_string(Level level) {
    switch (level) {
        case Level::TRACE:   return "TRACE";
        case Level::DEBUG:   return "DEBUG";
        case Level::INFO:    return "INFO";
        case Level::WARN:    return "WARN";
        case Level::ERROR:   return "ERROR";
        case Level::CRITICAL: return "CRITICAL";
        case Level::OFF:     return "OFF";
        default:             return "UNKNOWN";
    }
}

// =============================================================================
// Logger Interface
// =============================================================================

class ILogger {
public:
    virtual ~ILogger() = default;

    virtual void trace(const std::string& msg) = 0;
    virtual void debug(const std::string& msg) = 0;
    virtual void info(const std::string& msg) = 0;
    virtual void warn(const std::string& msg) = 0;
    virtual void error(const std::string& msg) = 0;
    virtual void critical(const std::string& msg) = 0;

    virtual void set_level(Level level) = 0;
    virtual Level get_level() const = 0;
};

// =============================================================================
// Logger Configuration
// =============================================================================

struct LoggerConfig {
    Level console_level = Level::INFO;
    Level file_level = Level::DEBUG;
    std::string log_file = "evacsim.log";
    bool flush_on = true;
    bool enable_console = true;
};

// =============================================================================
// Logging Functions
// =============================================================================

// Initialize logging system
void initialize(const LoggerConfig& config);

// Initialize with default config
void initialize(const std::string& level = "info");

// Shutdown logging system
void shutdown();

// Get the global logger
ILogger* get_logger();

// Check if logging is initialized
bool is_initialized();

// =============================================================================
// Convenience Macros
// =============================================================================

// Use spdlog's convenience macros for formatting
// These are defined as no-ops if logging is not initialized

#define LOG_TRACE(...) SPDLOG_TRACE(__VA_ARGS__)
#define LOG_DEBUG(...) SPDLOG_DEBUG(__VA_ARGS__)
#define LOG_INFO(...) SPDLOG_INFO(__VA_ARGS__)
#define LOG_WARN(...) SPDLOG_WARN(__VA_ARGS__)
#define LOG_ERROR(...) SPDLOG_ERROR(__VA_ARGS__)
#define LOG_CRITICAL(...) SPDLOG_CRITICAL(__VA_ARGS__)

// =============================================================================
// Structured Logging Helpers
// =============================================================================

// Log simulation start
void log_simulation_start(uint64_t seed, const std::string& mode);

// Log simulation end
void log_simulation_end(double elapsed_seconds, size_t agent_count, size_t exit_count);

// Log parameter load
void log_params_loaded(const std::string& params_dir, size_t file_count);

// Log validation failure
void log_validation_failure(const std::string& check_name, const std::string& details);

}  // namespace log
}  // namespace evacsim
