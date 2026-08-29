# EVAC-SIM API Reference

**Version:** 1.0.0 | **Status:** Phase 0 Complete | **Last Updated:** 2026-08-29

---

## Overview

This document provides API reference for the EVAC-SIM core modules. All modules are header-only where possible for fast compilation.

---

## Core Modules

### types.hpp - Fundamental Types

```cpp
#include <evac-sim/types.hpp>
```

#### Vec2 - 2D Vector

```cpp
struct Vec2 {
    float x;
    float y;
    
    // Constructors
    Vec2() : x(0), y(0) {}
    Vec2(float x, float y) : x(x), y(y) {}
    
    // Operators
    Vec2 operator+(const Vec2& other) const;
    Vec2 operator-(const Vec2& other) const;
    Vec2 operator*(float scalar) const;
    Vec2 operator/(float scalar) const;
    Vec2& operator+=(const Vec2& other);
    Vec2& operator-=(const Vec2& other);
    Vec2& operator*=(float scalar);
    Vec2& operator/=(float scalar);
    
    // Methods
    float length() const;           // Euclidean norm
    float length_squared() const;   // |v|^2 (faster, avoids sqrt)
    Vec2 normalized() const;        // Unit vector
    float dot(const Vec2& other) const;
    float cross(const Vec2& other) const;  // 2D cross product (scalar)
    
    // Constants
    static Vec2 zero();
    static Vec2 unit_x();
    static Vec2 unit_y();
};

// Example
Vec2 position(1.0f, 2.0f);
Vec2 velocity(0.5f, -0.3f);
float speed = velocity.length();           // 0.583
Vec2 displacement = velocity * 0.5f;      // (0.25, -0.15)
```

#### Timeline - Simulation Time

```cpp
struct Timeline {
    float current_time;    // Current simulation time (seconds)
    float end_time;       // Simulation end time (seconds)
    float dt;             // Timestep size (seconds, default 0.5)
    uint64_t step;        // Current step number
    
    // Methods
    void advance();                   // Advance by dt
    void advance(float delta);        // Advance by custom delta
    bool finished() const;            // current_time >= end_time
    void reset(float start = 0.0f);   // Reset to start time
    
    // Constants
    static constexpr float DEFAULT_DT = 0.5f;  // 2 Hz update rate
};
```

#### OccupantClass - Occupant Categories

```cpp
enum class OccupantClass : uint8_t {
    Adult,           // Default, Weidmann class A
    Child,           // Age < 15, slower walking
    Elderly,         // Age > 65, slower walking
    MobilityImpaired,// Wheelchair, confined to level
    Familiar         // Route familiarity bonus
};
```

#### EventType - Simulation Events

```cpp
enum class EventType : uint8_t {
    SimulationStart,
    FireDetected,
    AlarmActivated,
    AgentEvacuate,      // Agent starts moving
    AgentExit,         // Agent exits building
    Congestion,        // Flow jam detected
    SimulationEnd
};
```

#### SimMode - Simulation Mode

```cpp
enum class SimMode : uint8_t {
    Hydraulic,    // SFPE network flow
    Steering,    // ORCA agent-based
    Hybrid       // Hydraulic → Steering transition
};
```

#### Result<T> - Error Handling

```cpp
template<typename T>
struct Result {
    bool success;
    T value;
    ErrorCode error;
    std::string message;
    
    // Check success/failure
    explicit operator bool() const { return success; }
    bool has_value() const { return success; }
    
    // Access value (undefined if !success)
    T& operator*();
    T* operator->();
    const T& operator*() const;
    const T* operator->() const;
    
    // Factory methods
    static Result ok(T val);
    static Result err(ErrorCode code, const std::string& msg);
};

// Example
Result<Vec2> compute_velocity(float speed, float angle) {
    if (speed < 0) {
        return Result<Vec2>::err(
            ErrorCode::InvalidParameter,
            "Speed cannot be negative"
        );
    }
    return Result<Vec2>::ok(Vec2(
        speed * std::cos(angle),
        speed * std::sin(angle)
    ));
}
```

---

### errors.hpp - Error Handling

```cpp
#include <evac-sim/errors.hpp>
```

#### ErrorCode - Error Categories

```cpp
enum class ErrorCode : uint32_t {
    None = 0,
    
    // Configuration errors (0x1xxx)
    ConfigFileNotFound = 0x1001,
    ConfigParseError = 0x1002,
    ConfigMissingRequired = 0x1003,
    ConfigInvalidValue = 0x1004,
    
    // Parameter errors (0x2xxx)
    ParamNotFound = 0x2001,
    ParamOutOfRange = 0x2002,
    ParamTypeMismatch = 0x2003,
    
    // Building model errors (0x3xxx)
    BuildingInvalid = 0x3001,
    BuildingMissingFloor = 0x3002,
    BuildingMissingExit = 0x3003,
    
    // Simulation errors (0x4xxx)
    SimDivergence = 0x4001,
    SimNaNDetected = 0x4002,
    SimNegativeTime = 0x4003,
    
    // I/O errors (0x5xxx)
    IoFileNotFound = 0x5001,
    IoWriteError = 0x5002,
    IoReadError = 0x5003,
    
    // Internal errors (0xFFFF)
    InternalError = 0xFFFF
};
```

#### ErrorSeverity - Severity Levels

```cpp
enum class ErrorSeverity : uint8_t {
    Debug,      // Debug info, ignore in release
    Info,       // Informational
    Warning,    // Recoverable issue
    Error,      // Operation failed
    Critical    // Simulation must abort
};
```

#### EvacsimError - Single Error

```cpp
struct EvacsimError {
    ErrorCode code;
    ErrorSeverity severity;
    std::string message;
    std::string context;  // Function/file/line context
    uint64_t timestamp;  // Simulation time (0 for init errors)
    
    bool is_recoverable() const;
    bool is_fatal() const;
    std::string to_string() const;
};
```

#### ErrorCollector - Error Aggregation

```cpp
class ErrorCollector {
public:
    void add(const EvacsimError& error);
    void add(ErrorCode code, ErrorSeverity sev, 
             const std::string& msg, const std::string& ctx = "");
    
    size_t count() const;
    bool has_errors() const;      // Severity >= Error
    bool has_warnings() const;    // Severity >= Warning
    bool has_critical() const;    // Severity == Critical
    
    void clear();
    std::vector<EvacsimError> get_errors() const;
    std::vector<EvacsimError> get_warnings() const;
    
    void report() const;  // Print to logger
    bool ok() const;      // !has_errors()
};

// Example
ErrorCollector errors;
errors.add(ErrorCode::ParamOutOfRange, ErrorSeverity::Warning,
           "Door width reduced to minimum", "configure_doors");

if (!errors.ok()) {
    errors.report();
    return Result<void>::err(ErrorCode::ConfigInvalidValue, 
                            "Configuration has errors");
}
```

---

### logging.hpp - Logging

```cpp
#include <evac-sim/logging.hpp>
```

#### Logger - Logging Interface

```cpp
class Logger {
public:
    enum class Level { Debug, Info, Warning, Error, Critical };
    
    virtual ~Logger() = default;
    
    virtual void debug(const std::string& msg) = 0;
    virtual void info(const std::string& msg) = 0;
    virtual void warning(const std::string& msg) = 0;
    virtual void error(const std::string& msg) = 0;
    virtual void critical(const std::string& msg) = 0;
    
    void log(Level level, const std::string& msg);
    void set_level(Level min_level);
};

// Global logger instance
Logger& get_logger();

// Example
get_logger().info("Starting simulation");
get_logger().debug("Agent count: {}", 150);
get_logger().warning("Flow rate below threshold");
```

#### SpdlogLogger - spdlog Implementation

```cpp
class SpdlogLogger : public Logger {
public:
    // Construct with console output
    explicit SpdlogLogger(const std::string& name = "evacsim");
    
    // Construct with file output
    SpdlogLogger(const std::string& name, const std::string& filename);
    
    // Configure pattern
    void set_pattern(const std::string& pattern);
};
```

---

### config.hpp - Configuration

```cpp
#include <evac-sim/config.hpp>
```

#### Config - Configuration Container

```cpp
class Config {
public:
    // Load from TOML file
    static Result<Config> from_file(const std::string& path);
    
    // Load from TOML string
    static Result<Config> from_string(const std::string& toml);
    
    // Command line arguments
    static Config from_args(int argc, char** argv);
    
    // Accessors
    SimMode mode() const;
    uint64_t seed() const;
    float end_time() const;
    float timestep() const;
    const std::string& building_file() const;
    const std::string& output_dir() const;
    const std::string& log_level() const;
    
    // Parameter access
    const Params& params() const;
    
    // Validation
    Result<void> validate() const;
};

// Example
Config config = Config::from_args(argc, argv).value();
if (config.mode() == SimMode::Hydraulic) {
    // Use hydraulic parameters
}
```

---

### params.hpp - Parameters

```cpp
#include <evac-sim/params.hpp>
```

#### Params - Parameter Container

```cpp
struct Params {
    SFPEParams sfpe;
    WeidmannParams weidmann;
    ProfileParams profiles;
    PremovementParams premovement;
    SleepingParams sleeping;
    NotificationParams notification;
    ORCAParams orca;
    ContactParams contact;
    ImpatienceParams impatience;
    CodesParams codes;
    PresetParams presets;
};

// Load parameters from TOML files
Result<Params> load_params(const std::string& params_dir);
```

#### SFPE Parameters

```cpp
struct SFPEParams {
    // Door widths (meters) [P1]
    float door_width_min;      // 0.5m (wheelchair)
    float door_width_typical;  // 0.9m (single)
    float door_width_double;   // 1.8m (double)
    
    // Flow rates (persons/meter/second) [P1]
    float specific_flow_rate;  // 0.91 p/m/s (horizontal)
    float specific_flow_stair; // 0.65 p/m/s (stairs)
    
    // Jam factors [P1]
    float jam_factor_room;     // 2.0
    float jam_factor_door;     // 1.5
    float jam_factor_stair;    // 3.0
};
```

#### Weidmann Parameters

```cpp
struct WeidmannParams {
    // Density-speed relation: v = v0 * (1 - e^(-K * (1 - rho/rho_max)))
    float v0_standing;         // 1.0 m/s (Fruin 1971) [P1]
    float v0_walking;          // 1.2 m/s (adults) [P1]
    float v_max;               // 2.0 m/s (max walking)
    float K_decay;             // 5.4 (Weidmann 1993) [P1]
    
    // Density limits (persons/m²)
    float rho_max;             // 3.8 p/m² (standing) [P1]
    float rho_comfort;         // 0.5 p/m² (comfortable) [P1]
};
```

---

### philox.hpp - Deterministic RNG

```cpp
#include <evac-sim/philox.hpp>
```

#### Philox - Counter-Based RNG

```cpp
class Philox {
public:
    // Constructors
    Philox();                              // Default seed 0
    explicit Philox(uint64_t seed);        // Global seed only
    Philox(uint64_t seed, uint32_t agent_id);  // Per-agent stream
    
    // Draw random values
    uint32_t operator()();                 // 32-bit unsigned
    
    // Float conversions
    float uniform();                       // [0, 1)
    float uniform_closed();                // [0, 1]
    float normal();                       // N(0, 1)
    float exponential(float lambda = 1.0f); // Exp(λ)
    
    // Utility
    void reset();                          // Reset to initial state
    uint64_t current_counter() const;      // Current counter value
    
private:
    uint64_t key_;
    uint64_t counter_;
};
```

#### Per-Agent Stream Factory

```cpp
// Create RNG for agent i
Philox make_agent_rng(uint64_t global_seed, uint32_t agent_id) {
    return Philox(global_seed, agent_id);
}

// Example: Initialize agent population
std::vector<Philox> create_agent_rngs(uint64_t seed, size_t count) {
    std::vector<Philox> rngs;
    rngs.reserve(count);
    for (size_t i = 0; i < count; i++) {
        rngs.emplace_back(seed, static_cast<uint32_t>(i));
    }
    return rngs;
}
```

---

## Usage Examples

### Basic Simulation Setup

```cpp
#include <evac-sim/config.hpp>
#include <evac-sim/logging.hpp>
#include <evac-sim/params.hpp>
#include <evac-sim/philox.hpp>

int main(int argc, char** argv) {
    // Load configuration
    auto config = Config::from_args(argc, argv);
    if (!config) {
        std::cerr << "Config error: " << config.message << "\n";
        return 1;
    }
    
    // Initialize logging
    auto logger = std::make_shared<SpdlogLogger>("evacsim");
    logger->set_level(Logger::Level::Info);
    
    // Load parameters
    auto params = load_params("params/");
    if (!params) {
        logger->error("Failed to load parameters");
        return 1;
    }
    
    // Create RNG for simulation
    Philox rng(config->seed(), 0);
    
    logger->info("EVAC-SIM initialized");
    logger->info("Mode: {}", 
        config->mode() == SimMode::Hydraulic ? "Hydraulic" : "Steering");
    
    // ... run simulation
    
    return 0;
}
```

### Error Handling Pattern

```cpp
Result<Building> load_building(const std::string& path) {
    ErrorCollector errors;
    
    // Validate path
    if (path.empty()) {
        return Result<Building>::err(
            ErrorCode::ConfigMissingRequired,
            "Building path is empty"
        );
    }
    
    // Load and parse
    auto data = read_json_file(path);
    if (!data) {
        errors.add(ErrorCode::IoReadError, ErrorSeverity::Error,
                   "Failed to read building file", path);
        return Result<Building>::err(errors.get_errors()[0].code,
                                      errors.get_errors()[0].message);
    }
    
    // Build model
    Building building;
    if (auto result = building.load(*data); !result) {
        return result;
    }
    
    return Result<Building>::ok(std::move(building));
}
```

---

## References

- [SPEC.md](../SPEC.md) - Full specification
- [DETERMINISM.md](DETERMINISM.md) - RNG details
- [ARCHITECTURE.md](ARCHITECTURE.md) - System architecture

---

*Last updated: 2026-08-29 (Phase 0 completion)*
