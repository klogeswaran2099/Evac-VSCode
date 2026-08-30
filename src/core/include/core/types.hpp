// =============================================================================
// EVAC-SIM: Core Type Definitions
// =============================================================================
//
// This file provides fundamental types used throughout the simulation.
// All types follow the naming conventions in the spec.
//
// Key principles:
//   - Use fixed-width integers for cross-platform compatibility
//   - Use radians for angles (not degrees)
//   - Use SI units throughout (meters, seconds, kg)
//   - Prefer struct over class for data-only types
//
// =============================================================================

#pragma once

#include <cstdint>
#include <array>
#include <vector>
#include <string>
#include <optional>
#include <cmath>

namespace evacsim {

// =============================================================================
// Fundamental Numeric Types
// =============================================================================

using int8  = std::int8_t;
using int16 = std::int16_t;
using int32 = std::int32_t;
using int64 = std::int64_t;

using uint8  = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;
using uint64 = std::uint64_t;

// Floating-point types
using float32 = float;
using float64 = double;

// =============================================================================
// Simulation Constants
// =============================================================================

// Time step (fixed dt for determinism)
constexpr float32 SIM_DT = 1.0f / 60.0f;  // 60 FPS
constexpr float32 SIM_DT_MS = 1000.0f * SIM_DT;  // ~16.67 ms per frame

// Maximum values
constexpr uint32 MAX_AGENTS = 100000;
constexpr uint32 MAX_FLOORS = 100;
constexpr uint32 MAX_ROOMS = 10000;

// =============================================================================
// 2D Vector (meters)
// =============================================================================

struct Vec2 {
    float32 x = 0.0f;
    float32 y = 0.0f;

    Vec2() = default;
    Vec2(float32 x, float32 y) : x(x), y(y) {}

    Vec2 operator+(const Vec2& other) const { return Vec2(x + other.x, y + other.y); }
    Vec2 operator-(const Vec2& other) const { return Vec2(x - other.x, y - other.y); }
    Vec2 operator*(float32 scalar) const { return Vec2(x * scalar, y * scalar); }
    Vec2 operator/(float32 scalar) const { return Vec2(x / scalar, y / scalar); }

    Vec2& operator+=(const Vec2& other) { x += other.x; y += other.y; return *this; }
    Vec2& operator-=(const Vec2& other) { x -= other.x; y -= other.y; return *this; }
    Vec2& operator*=(float32 scalar) { x *= scalar; y *= scalar; return *this; }

    float32 dot(const Vec2& other) const { return x * other.x + y * other.y; }
    float32 cross(const Vec2& other) const { return x * other.y - y * other.x; }

    float32 length_squared() const { return x * x + y * y; }
    float32 length() const { return sqrtf(length_squared()); }

    Vec2 normalized() const {
        float32 len = length();
        return len > 0.0f ? Vec2(x / len, y / len) : Vec2(0.0f, 0.0f);
    }

    bool operator==(const Vec2& other) const {
        return x == other.x && y == other.y;
    }

    bool operator!=(const Vec2& other) const { return !(*this == other); }
};

// =============================================================================
// Agent Identifier
// =============================================================================

using AgentId = uint32;
constexpr AgentId INVALID_AGENT_ID = 0xFFFFFFFF;

// =============================================================================
// Time Types (seconds)
// =============================================================================

using Time = float32;
constexpr Time INVALID_TIME = -1.0f;

// RSET timeline components (from spec §0)
struct Timeline {
    Time t_det = 0.0f;   // Ignition → detection
    Time t_warn = 0.0f;  // Detection → notification
    Time t_pre = 0.0f;    // Notification → first purposive movement
    Time t_trav = 0.0f;   // Movement toward safety (unimpeded)
    Time t_flow = 0.0f;   // Congestion clearance time

    Time t_RSET() const { return t_det + t_warn + t_pre + t_trav + t_flow; }
};

// =============================================================================
// Density and Flow Types
// =============================================================================

// Density (people per square meter)
using Density = float32;
constexpr Density DENSITY_MIN = 0.0f;
constexpr Density DENSITY_MAX = 5.4f;  // Hexagonal packing limit

// Speed (meters per second)
using Speed = float32;
constexpr Speed SPEED_MIN = 0.0f;
constexpr Speed SPEED_MAX = 2.0f;

// Specific flow (people per second per meter)
using SpecificFlow = float32;

// Flow (people per second)
using Flow = float32;

// Width (meters)
using Width = float32;

// =============================================================================
// Occupant Classes
// =============================================================================

enum class OccupantClass : uint8 {
    ADULT = 0,
    CHILD = 1,
    ELDERLY = 2,
    WHEELCHAIR = 3,
    COUNT
};

// =============================================================================
// Event Types (for provenance)
// =============================================================================

enum class EventType : uint8 {
    INCIDENT = 0,       // [I] Real incident
    CIRCULATION = 1,     // [C] Normal circulation
    ANNOUNCED = 2,       // [AE] Announced drill
    UNANNOUNCED = 3,     // [UE] Unannounced drill
    EXPERIMENTAL = 4,    // [ET] Experimental trial
    COUNT
};

// =============================================================================
// Simulation Mode
// =============================================================================

enum class SimMode : uint8 {
    HYDRAULIC = 0,   // SFPE network-flow
    STEERING = 1,    // Agent-based ORCA
    COUNT
};

// =============================================================================
// Result Type (for error handling)
// =============================================================================

template<typename T>
struct Result {
    bool success = false;
    T value{};
    std::string error_message;

    static Result success_result(T val) { return Result{true, val, ""}; }
    static Result error_result(const std::string& msg) { return Result{false, {}, msg}; }

    explicit operator bool() const { return success; }
    const T& operator*() const { return value; }
    const T* operator->() const { return &value; }
};

// Result<void> specialization
template<>
struct Result<void> {
    bool success = false;
    std::string error_message;

    static Result success_result() { return Result{true, ""}; }
    static Result error_result(const std::string& msg) { return Result{false, msg}; }

    explicit operator bool() const { return success; }
};

// =============================================================================
// Version Info
// =============================================================================

struct Version {
    uint16 major = 1;
    uint16 minor = 0;
    uint16 patch = 0;

    std::string to_string() const {
        return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
    }
};

// =============================================================================
// Provenance Tags
// =============================================================================

enum class Provenance : uint8 {
    P1 = 0,          // Primary source in hand
    P2 = 1,          // Secondary sources, pending primary
    P3 = 2,           // Engineering judgment
    P2_PENDING = 3,   // Pending extraction
    UNKNOWN = 4
};

}  // namespace evacsim
