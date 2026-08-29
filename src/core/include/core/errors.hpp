// =============================================================================
// EVAC-SIM: Error Handling System
// =============================================================================
//
// Every error has a code, a severity, a user-readable message, a context
// string identifying WHERE it occurred, and a remediation hint.
//
// Malformed input NEVER produces silent success (NFR-10).
//
// Error hierarchy:
//   - PARAM_ERROR: Parameter loading/validation errors
//   - BUILDING_ERROR: Building geometry/parsing errors
//   - SIMULATION_ERROR: Runtime simulation errors
//   - IO_ERROR: File I/O errors
//   - INTERNAL_ERROR: Unexpected internal state
//
// =============================================================================

#pragma once

#include <string>
#include <stdexcept>
#include <optional>

namespace evacsim {
namespace errors {

// =============================================================================
// Error Codes
// =============================================================================

enum class ErrorCode : uint32 {
    // Success (no error)
    NONE = 0,

    // Parameter errors (4000-4999)
    PARAM_FILE_MISSING = 4001,
    PARAM_SCHEMA_VERSION = 4002,
    PARAM_VALIDATION_FAILURE = 4003,
    PARAM_PROVENANCE_MISSING = 4004,
    PARAM_OUT_OF_RANGE = 4005,
    PARAM_TYPE_MISMATCH = 4006,
    PARAM_REFERENCE_MISSING = 4007,

    // Building errors (5000-5999)
    BUILDING_PARSE_ERROR = 5001,
    BUILDING_GEOMETRY_INVALID = 5002,
    BUILDING_NO_EXIT = 5003,
    BUILDING_DISCONNECTED = 5004,
    BUILDING_REACHABILITY_ERROR = 5005,

    // Simulation errors (6000-6999)
    SIM_INVALID_STATE = 6001,
    SIM_DIVISION_BY_ZERO = 6002,
    SIM_NAN_DETECTED = 6003,
    SIM_INSTABILITY = 6004,
    SIM_TIMEOUT = 6005,

    // I/O errors (7000-7999)
    IO_FILE_NOT_FOUND = 7001,
    IO_FILE_PERMISSION = 7002,
    IO_PARSE_ERROR = 7003,
    IO_WRITE_ERROR = 7004,

    // Internal errors (9000-9999)
    INTERNAL_ASSERTION_FAILED = 9001,
    INTERNAL_UNREACHABLE = 9002,
    INTERNAL_LOCK_ERROR = 9003,
};

// =============================================================================
// Error Severity
// =============================================================================

enum class ErrorSeverity : uint8 {
    INFO = 0,      // Informational
    WARNING = 1,   // Warning (can continue)
    ERROR = 2,      // Error (cannot continue)
    FATAL = 3      // Fatal (program must terminate)
};

// =============================================================================
// Error Context
// =============================================================================

struct ErrorContext {
    ErrorCode code = ErrorCode::NONE;
    ErrorSeverity severity = ErrorSeverity::INFO;
    std::string message;
    std::string location;    // File, function, line
    std::string param_path;  // Path in parameter tree
    std::string remediation; // How to fix

    ErrorContext() = default;

    ErrorContext(ErrorCode c, ErrorSeverity s, const std::string& msg,
                 const std::string& loc = "",
                 const std::string& path = "",
                 const std::string& fix = "")
        : code(c), severity(s), message(msg),
          location(loc), param_path(path), remediation(fix) {}

    std::string to_string() const {
        std::string result;
        result += "[" + std::to_string(static_cast<int>(severity)) + "] ";
        result += "[" + std::to_string(static_cast<int>(code)) + "] ";
        result += message;
        if (!location.empty()) result += " (at " + location + ")";
        if (!param_path.empty()) result += " [param: " + param_path + "]";
        if (!remediation.empty()) result += "\n  Fix: " + remediation;
        return result;
    }

    bool is_fatal() const { return severity == ErrorSeverity::FATAL; }
    bool is_error() const { return severity >= ErrorSeverity::ERROR; }
    bool is_warning() const { return severity == ErrorSeverity::WARNING; }
};

// =============================================================================
// Error Exception
// =============================================================================

class EvacsimError : public std::runtime_error {
public:
    const ErrorContext ctx;

    EvacsimError(const ErrorContext& context)
        : std::runtime_error(context.message), ctx(context) {}

    EvacsimError(ErrorCode code, ErrorSeverity severity,
                  const std::string& message,
                  const std::string& location = "",
                  const std::string& param_path = "",
                  const std::string& remediation = "")
        : std::runtime_error(message),
          ctx(code, severity, message, location, param_path, remediation) {}

    const char* what() const noexcept override {
        return ctx.to_string().c_str();
    }
};

// =============================================================================
// Error Handler Interface
// =============================================================================

class IErrorHandler {
public:
    virtual ~IErrorHandler() = default;
    virtual void handle(const ErrorContext& error) = 0;
    virtual bool has_errors() const = 0;
    virtual bool has_fatal_errors() const = 0;
    virtual const ErrorContext* get_first_error() const = 0;
    virtual void clear() = 0;
};

// =============================================================================
// Default Error Handler (collects all errors)
// =============================================================================

class ErrorCollector : public IErrorHandler {
public:
    void handle(const ErrorContext& error) override {
        if (error.is_fatal()) {
            fatal_errors_ = true;
        }
        if (error.is_error()) {
            error_count_++;
        }
        if (error.is_warning()) {
            warning_count_++;
        }
        errors_.push_back(error);
    }

    bool has_errors() const override { return error_count_ > 0; }
    bool has_fatal_errors() const override { return fatal_errors_; }

    const ErrorContext* get_first_error() const override {
        if (errors_.empty()) return nullptr;
        for (const auto& err : errors_) {
            if (err.is_error()) return &err;
        }
        return nullptr;
    }

    void clear() override {
        errors_.clear();
        error_count_ = 0;
        warning_count_ = 0;
        fatal_errors_ = false;
    }

    size_t error_count() const { return error_count_; }
    size_t warning_count() const { return warning_count_; }
    const std::vector<ErrorContext>& all_errors() const { return errors_; }

private:
    std::vector<ErrorContext> errors_;
    size_t error_count_ = 0;
    size_t warning_count_ = 0;
    bool fatal_errors_ = false;
};

// =============================================================================
// Assertion Macros
// =============================================================================

#ifdef NDEBUG
    #define EVACSIM_ASSERT(condition, message) ((void)0)
    #define EVACSIM_UNREACHABLE() throw EvacsimError( \
        ErrorCode::INTERNAL_UNREACHABLE, \
        ErrorSeverity::FATAL, \
        "Unreachable code reached", \
        __FILE__ ":" + std::to_string(__LINE__))
#else
    #define EVACSIM_ASSERT(condition, message) \
        do { \
            if (!(condition)) { \
                throw EvacsimError( \
                    ErrorCode::INTERNAL_ASSERTION_FAILED, \
                    ErrorSeverity::FATAL, \
                    message, \
                    __FILE__ ":" + std::to_string(__LINE__)); \
            } \
        } while(false)

    #define EVACSIM_UNREACHABLE() throw EvacsimError( \
        ErrorCode::INTERNAL_UNREACHABLE, \
        ErrorSeverity::FATAL, \
        "Unreachable code reached", \
        __FILE__ ":" + std::to_string(__LINE__))
#endif

// =============================================================================
// NaN Detection
// =============================================================================

inline bool is_nan(float32 value) {
    return value != value;  // NaN is the only float that is not equal to itself
}

inline bool is_finite(float32 value) {
    return is_nan(value) == false && std::isfinite(value);
}

#define EVACSIM_ASSERT_FINITE(value, name) \
    EVACSIM_ASSERT(is_finite(value), \
        std::string(name) + " is not finite: " + std::to_string(value))

}  // namespace errors
}  // namespace evacsim
