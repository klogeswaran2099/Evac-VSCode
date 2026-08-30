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

namespace evacsim {
namespace schema {

// =============================================================================
// Validation Error
// =============================================================================

struct ValidationError {
    std::string path;      // JSON path to error
    std::string message;   // Error description
    ErrorCode code;        // Error code

    ValidationError(const std::string& p, const std::string& msg, ErrorCode c)
        : path(p), message(msg), code(c) {}
};

using ValidationErrors = std::vector<ValidationError>;

// =============================================================================
// Schema Rules
// =============================================================================

// Required fields
constexpr const char* FIELD_NAME = "name";
constexpr const char* FIELD_DESCRIPTION = "description";
constexpr const char* FIELD_FLOORS = "floors";

// Floor fields
constexpr const char* FIELD_LEVEL = "level";
constexpr const char* FIELD_HEIGHT = "height";
constexpr const char* FIELD_ROOMS = "rooms";

// Room fields
constexpr const char* FIELD_ID = "id";
constexpr const char* FIELD_GEOMETRY = "geometry";
constexpr const char* FIELD_CAPACITY = "capacity";
constexpr const char* FIELD_TYPE = "type";

// Door fields
constexpr const char* FIELD_DOORS = "doors";
constexpr const char* FIELD_WIDTH = "width";
constexpr const char* FIELD_POINTS = "points";
constexpr const char* FIELD_ROOM_A = "room_a";
constexpr const char* FIELD_ROOM_B = "room_b";
constexpr const char* FIELD_IS_EXIT = "is_exit";
constexpr const char* FIELD_IS_STAIR = "is_stair";

// Stairwell fields
constexpr const char* FIELD_STAIRWELLS = "stairwells";
constexpr const char* FIELD_SLOPE = "slope";
constexpr const char* FIELD_LEVELS = "levels";

// Default values
constexpr float32 DEFAULT_FLOOR_HEIGHT = 3.0f;  // meters [P1]
constexpr float32 DEFAULT_DOOR_WIDTH = 0.9f;    // meters [P1]
constexpr float32 DEFAULT_STAIR_WIDTH = 1.0f;   // meters
constexpr float32 DEFAULT_STAIR_SLOPE = 0.5f;    // rise/run

// Validation limits
constexpr float32 MIN_FLOOR_HEIGHT = 1.0f;   // meters
constexpr float32 MAX_FLOOR_HEIGHT = 10.0f;  // meters
constexpr float32 MIN_DOOR_WIDTH = 0.5f;     // meters (wheelchair)
constexpr float32 MAX_DOOR_WIDTH = 5.0f;     // meters
constexpr float32 MIN_STAIR_WIDTH = 0.5f;    // meters
constexpr float32 MAX_STAIR_WIDTH = 3.0f;     // meters

// =============================================================================
// Validation Functions
// =============================================================================

// Validate building name
ValidationErrors validate_name(const std::string& name);

// Validate floor number
ValidationErrors validate_level(uint32 level);

// Validate floor height
ValidationErrors validate_height(float32 height);

// Validate room geometry
ValidationErrors validate_geometry(const std::vector<Vec2>& vertices);

// Validate room capacity
ValidationErrors validate_capacity(uint32 capacity);

// Validate door width
ValidationErrors validate_door_width(float32 width);

// Validate door points
ValidationErrors validate_door_points(const std::vector<Vec2>& points);

// Validate stairwell slope
ValidationErrors validate_stair_slope(float32 slope);

// Validate entire building schema
ValidationErrors validate_building(const Building& building);

// =============================================================================
// Schema Descriptions (for documentation)
// =============================================================================

// JSON Schema (draft 7) for building files
std::string building_schema_json();

}  // namespace schema
}  // namespace evacsim
