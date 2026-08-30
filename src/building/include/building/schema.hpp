// =============================================================================
// EVAC-SIM: Building JSON Schema
// =============================================================================
//
// This file defines the JSON schema for building model loading.
// It provides validation rules and default values for building JSON files.
//
// FR-24: No hardcoded physics constants - all from params.hpp
//
// =============================================================================

#pragma once

#include <building/building.hpp>
#include <building/floor.hpp>
#include <building/geometry.hpp>
#include <evac-sim/errors.hpp>
#include <string>
#include <vector>
#include <optional>
#include <sstream>

namespace evacsim {
namespace schema {

// =============================================================================
// Validation Error
// =============================================================================

struct ValidationError {
    std::string path;      // JSON path to error
    std::string message;   // Error description
    ErrorCode code;        // Error code

    ValidationError() : code(ErrorCode::None) {}
    ValidationError(const std::string& p, const std::string& msg, ErrorCode c)
        : path(p), message(msg), code(c) {}
};

using ValidationErrors = std::vector<ValidationError>;

// =============================================================================
// Schema Constants (from SFPE Handbook 5th Ed. [P1])
// =============================================================================

// Floor heights (meters)
constexpr float32 DEFAULT_FLOOR_HEIGHT = 3.0f;     // Standard office
constexpr float32 MIN_FLOOR_HEIGHT = 1.0f;       // Minimum
constexpr float32 MAX_FLOOR_HEIGHT = 10.0f;      // Maximum

// Door widths (meters)
constexpr float32 DEFAULT_DOOR_WIDTH = 0.9f;     // Standard single door [P1]
constexpr float32 MIN_DOOR_WIDTH = 0.5f;         // Wheelchair access [P1]
constexpr float32 MAX_DOOR_WIDTH = 5.0f;         // Maximum

// Stair widths (meters)
constexpr float32 DEFAULT_STAIR_WIDTH = 1.0f;     // Minimum required [P1]
constexpr float32 MIN_STAIR_WIDTH = 0.5f;         // Absolute minimum
constexpr float32 MAX_STAIR_WIDTH = 3.0f;         // Maximum

// Stair slope (rise/run)
constexpr float32 DEFAULT_STAIR_SLOPE = 0.5f;     // 1:2 slope [P1]
constexpr float32 MIN_STAIR_SLOPE = 0.3f;         // Maximum slope
constexpr float32 MAX_STAIR_SLOPE = 0.8f;         // Minimum slope

// Room area limits (m²)
constexpr float32 MIN_ROOM_AREA = 1.0f;         // Minimum room size
constexpr float32 MAX_ROOM_AREA = 10000.0f;      // Maximum room size

// =============================================================================
// Validation Functions
// =============================================================================

// Validate building name
inline bool validate_name(const std::string& name, ValidationErrors& errors) {
    if (name.empty()) {
        errors.emplace_back("name", "Building name cannot be empty", ErrorCode::BuildingInvalid);
        return false;
    }
    if (name.length() > 256) {
        errors.emplace_back("name", "Building name too long (max 256 chars)", ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate floor number
inline bool validate_level(int32 level, ValidationErrors& errors) {
    if (level < 0) {
        errors.emplace_back("floors[].level", "Floor level cannot be negative", ErrorCode::BuildingInvalid);
        return false;
    }
    if (level > 200) {
        errors.emplace_back("floors[].level", "Floor level too high (max 200)", ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate floor height
inline bool validate_height(float32 height, ValidationErrors& errors) {
    if (height < MIN_FLOOR_HEIGHT || height > MAX_FLOOR_HEIGHT) {
        std::ostringstream oss;
        oss << "Floor height must be between " << MIN_FLOOR_HEIGHT
            << " and " << MAX_FLOOR_HEIGHT << " meters";
        errors.emplace_back("floors[].height", oss.str(), ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate room geometry
inline bool validate_geometry(const std::vector<Vec2>& vertices, ValidationErrors& errors) {
    if (vertices.size() < 3) {
        errors.emplace_back("floors[].rooms[].geometry",
            "Room must have at least 3 vertices",
            ErrorCode::BuildingInvalid);
        return false;
    }
    if (vertices.size() > 100) {
        errors.emplace_back("floors[].rooms[].geometry",
            "Room cannot have more than 100 vertices",
            ErrorCode::BuildingInvalid);
        return false;
    }

    // Check for minimum area
    float32 area = 0.0f;
    for (size_t i = 0; i < vertices.size(); ++i) {
        size_t j = (i + 1) % vertices.size();
        area += vertices[i].x * vertices[j].y;
        area -= vertices[j].x * vertices[i].y;
    }
    area = std::abs(area) * 0.5f;

    if (area < MIN_ROOM_AREA) {
        std::ostringstream oss;
        oss << "Room area must be at least " << MIN_ROOM_AREA << " m²";
        errors.emplace_back("floors[].rooms[].geometry", oss.str(), ErrorCode::BuildingInvalid);
        return false;
    }

    return true;
}

// Validate room capacity
inline bool validate_capacity(uint32 capacity, ValidationErrors& errors) {
    if (capacity > 100000) {
        errors.emplace_back("floors[].rooms[].capacity",
            "Room capacity cannot exceed 100,000",
            ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate door width
inline bool validate_door_width(float32 width, ValidationErrors& errors) {
    if (width < MIN_DOOR_WIDTH || width > MAX_DOOR_WIDTH) {
        std::ostringstream oss;
        oss << "Door width must be between " << MIN_DOOR_WIDTH
            << " and " << MAX_DOOR_WIDTH << " meters";
        errors.emplace_back("floors[].doors[].width", oss.str(), ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate door points
inline bool validate_door_points(const Vec2& a, const Vec2& b, ValidationErrors& errors) {
    float32 length = (b - a).length();
    if (length < 0.1f) {
        errors.emplace_back("floors[].doors[].points",
            "Door must be at least 0.1 meters long",
            ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate stairwell slope
inline bool validate_stair_slope(float32 slope, ValidationErrors& errors) {
    if (slope < MIN_STAIR_SLOPE || slope > MAX_STAIR_SLOPE) {
        std::ostringstream oss;
        oss << "Stair slope (rise/run) must be between " << MIN_STAIR_SLOPE
            << " and " << MAX_STAIR_SLOPE;
        errors.emplace_back("floors[].stairwells[].slope", oss.str(), ErrorCode::BuildingInvalid);
        return false;
    }
    return true;
}

// Validate entire building
inline bool validate_building(const Building& building, ValidationErrors& errors) {
    bool valid = true;

    // Validate name
    valid &= validate_name(building.name(), errors);

    // Validate floors
    for (const auto& [level, floor] : building.floors()) {
        (void)level;
        valid &= validate_height(floor.height(), errors);

        // Validate rooms
        for (const auto& room : floor.rooms()) {
            std::vector<Vec2> vertices;
            for (size_t i = 0; i < room.geometry.vertex_count(); ++i) {
                vertices.push_back(room.geometry.vertex(i).pos);
            }
            valid &= validate_geometry(vertices, errors);
            valid &= validate_capacity(room.capacity, errors);
        }

        // Validate doors
        for (const auto& door : floor.doors()) {
            valid &= validate_door_width(door.width, errors);
            valid &= validate_door_points(door.line.a.pos, door.line.b.pos, errors);
        }
    }

    // Must have at least one exit
    if (building.exit_door_count() == 0) {
        errors.emplace_back("exits", "Building must have at least one exit door",
                          ErrorCode::BuildingMissingExit);
        valid = false;
    }

    return valid;
}

// Get error summary
inline std::string error_summary(const ValidationErrors& errors) {
    if (errors.empty()) {
        return "No validation errors";
    }

    std::ostringstream oss;
    oss << "Validation errors (" << errors.size() << "):\n";
    for (const auto& err : errors) {
        oss << "  " << err.path << ": " << err.message << "\n";
    }
    return oss.str();
}

}  // namespace schema
}  // namespace evacsim
