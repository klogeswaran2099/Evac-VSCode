// =============================================================================
// EVAC-SIM: Building JSON Loader
// =============================================================================
//
// This file provides JSON loading functionality for the building model.
// It parses building JSON files and creates the internal Building representation.
//
// Usage:
//   auto result = BuildingLoader::load("building.json");
//   if (result) {
//       auto building = std::move(result.value());
//   }
//
// =============================================================================

#pragma once

#include <building/building.hpp>
#include <building/floor.hpp>
#include <building/schema.hpp>
#include <evac-sim/errors.hpp>
#include <string>
#include <memory>

namespace evacsim {

// =============================================================================
// Building Loader
// =============================================================================

class BuildingLoader {
public:
    // Load building from JSON file
    static Result<Building> load(const std::string& filename);

    // Load building from JSON string
    static Result<Building> parse(const std::string& json_content);

    // Load building with validation
    static Result<Building> load_validated(const std::string& filename);

private:
    // Internal parsing state
    std::string json_content_;
    size_t pos_ = 0;
    schema::ValidationErrors errors_;

    // Parse building from JSON
    Result<Building> parse_building();

    // Parse helpers
    void skip_whitespace();
    char peek_char();
    char next_char();
    bool try_parse_string(std::string& out);
    bool try_parse_number(float32& out);
    bool try_parse_integer(int32& out);
    bool try_parse_boolean(bool& out);
    bool try_parse_array_open();
    bool try_parse_array_close();
    bool try_parse_object_open();
    bool try_parse_object_close();
    bool try_parse_comma();
    bool try_parse_colon();

    // Building structure parsing
    bool parse_name(std::string& name);
    bool parse_floors(std::vector<std::pair<uint32, Floor>>& floors);
    bool parse_floor(Floor& floor);
    bool parse_rooms(Floor& floor);
    bool parse_room(Floor& floor, Room& room);
    bool parse_geometry(geometry::Polygon& polygon);
    bool parse_doors(Floor& floor);
    bool parse_door(Floor& floor, Door& door);
    bool parse_stairwells(Floor& floor);
    bool parse_stairwell(Stairwell& stairwell);

    // Error reporting
    void add_error(const std::string& path, const std::string& message, ErrorCode code);
};

// =============================================================================
// Implementation
// =============================================================================

inline Result<Building> BuildingLoader::load(const std::string& filename) {
    // Read file
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return Result<Building>::error_result("Could not open file: " + filename);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();

    return parse(content);
}

inline Result<Building> BuildingLoader::parse(const std::string& json_content) {
    BuildingLoader loader;
    loader.json_content_ = json_content;
    loader.pos_ = 0;

    auto result = loader.parse_building();

    if (!result) {
        // Return first error
        if (!loader.errors_.empty()) {
            return Result<Building>::error_result(loader.errors_[0].message);
        }
        return Result<Building>::error_result("Unknown parsing error");
    }

    return result;
}

inline Result<Building> BuildingLoader::load_validated(const std::string& filename) {
    auto result = load(filename);
    if (!result) {
        return result;
    }

    // Validate the loaded building
    schema::ValidationErrors validation_errors;
    if (!schema::validate_building(*result, validation_errors)) {
        std::string error_msg = schema::error_summary(validation_errors);
        return Result<Building>::error_result(error_msg);
    }

    // Check reachability
    auto reach_report = result->reachability_report();
    if (!reach_report.all_can_exit) {
        return Result<Building>::error_result(
            "Building validation failed: " + reach_report.message);
    }

    return result;
}

inline Result<Building> BuildingLoader::parse_building() {
    Building building;

    skip_whitespace();

    if (!try_parse_object_open()) {
        return Result<Building>::error_result("Expected '{' at start of JSON object");
    }

    bool has_name = false;
    bool has_floors = false;

    while (true) {
        skip_whitespace();

        // Check for end of object
        if (peek_char() == '}') {
            next_char();
            break;
        }

        if (has_name && has_floors) {
            // Extra fields - skip them
            std::string key;
            if (!try_parse_string(key)) {
                return Result<Building>::error_result("Expected string key");
            }
            skip_whitespace();
            if (!try_parse_colon()) {
                return Result<Building>::error_result("Expected ':'");
            }
            // Skip value (simple skip - in production, handle properly)
            // For now, return error for extra fields
            return Result<Building>::error_result("Unexpected field: " + key);
        }

        std::string key;
        if (!try_parse_string(key)) {
            return Result<Building>::error_result("Expected string key");
        }

        skip_whitespace();
        if (!try_parse_colon()) {
            return Result<Building>::error_result("Expected ':'");
        }
        skip_whitespace();

        if (key == "name") {
            if (!parse_name(building.name_)) {
                return Result<Building>::error_result("Failed to parse name");
            }
            has_name = true;
        } else if (key == "description") {
            if (!try_parse_string(building.description_)) {
                return Result<Building>::error_result("Failed to parse description");
            }
        } else if (key == "floors") {
            std::vector<std::pair<uint32, Floor>> floors;
            if (!parse_floors(floors)) {
                return Result<Building>::error_result("Failed to parse floors");
            }
            for (auto& [level, floor] : floors) {
                building.floors_[level] = std::move(floor);
            }
            has_floors = true;
        } else {
            return Result<Building>::error_result("Unknown field: " + key);
        }

        skip_whitespace();

        // Check for more fields or end
        if (peek_char() == ',') {
            next_char();
            continue;
        } else if (peek_char() == '}') {
            next_char();
            break;
        } else {
            return Result<Building>::error_result("Expected ',' or '}'");
        }
    }

    if (!has_name) {
        return Result<Building>::error_result("Missing required field: name");
    }
    if (!has_floors) {
        return Result<Building>::error_result("Missing required field: floors");
    }

    return Result<Building>::success_result(std::move(building));
}

// =============================================================================
// Parse Helpers
// =============================================================================

inline void BuildingLoader::skip_whitespace() {
    while (pos_ < json_content_.size()) {
        char c = json_content_[pos_];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            pos_++;
        } else {
            break;
        }
    }
}

inline char BuildingLoader::peek_char() {
    if (pos_ < json_content_.size()) {
        return json_content_[pos_];
    }
    return '\0';
}

inline char BuildingLoader::next_char() {
    if (pos_ < json_content_.size()) {
        return json_content_[pos_++];
    }
    return '\0';
}

inline bool BuildingLoader::try_parse_string(std::string& out) {
    skip_whitespace();

    if (peek_char() != '"') {
        return false;
    }
    next_char();  // consume '"'

    out.clear();
    while (pos_ < json_content_.size()) {
        char c = json_content_[pos_];
        if (c == '"') {
            next_char();  // consume '"'
            return true;
        }
        if (c == '\\') {
            next_char();
            if (pos_ < json_content_.size()) {
                char escaped = next_char();
                switch (escaped) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default: out.push_back(escaped); break;
                }
            }
        } else {
            out.push_back(c);
            pos_++;
        }
    }
    return false;  // Unterminated string
}

inline bool BuildingLoader::try_parse_number(float32& out) {
    skip_whitespace();

    size_t start = pos_;
    bool has_decimal = false;

    // Optional negative sign
    if (peek_char() == '-') {
        next_char();
    }

    // Integer part
    while (pos_ < json_content_.size()) {
        char c = peek_char();
        if (c >= '0' && c <= '9') {
            next_char();
        } else {
            break;
        }
    }

    // Decimal part
    if (peek_char() == '.') {
        has_decimal = true;
        next_char();
        while (pos_ < json_content_.size()) {
            char c = peek_char();
            if (c >= '0' && c <= '9') {
                next_char();
            } else {
                break;
            }
        }
    }

    // Parse the number
    std::string num_str = json_content_.substr(start, pos_ - start);
    try {
        out = std::stof(num_str);
        return true;
    } catch (...) {
        pos_ = start;
        return false;
    }
}

inline bool BuildingLoader::try_parse_integer(int32& out) {
    skip_whitespace();

    size_t start = pos_;
    bool negative = false;

    if (peek_char() == '-') {
        negative = true;
        next_char();
    }

    int32 value = 0;
    bool has_digits = false;

    while (pos_ < json_content_.size()) {
        char c = peek_char();
        if (c >= '0' && c <= '9') {
            has_digits = true;
            value = value * 10 + (c - '0');
            next_char();
        } else {
            break;
        }
    }

    if (!has_digits) {
        pos_ = start;
        return false;
    }

    out = negative ? -value : value;
    return true;
}

inline bool BuildingLoader::try_parse_boolean(bool& out) {
    skip_whitespace();

    if (json_content_.substr(pos_, 4) == "true") {
        out = true;
        pos_ += 4;
        return true;
    }
    if (json_content_.substr(pos_, 5) == "false") {
        out = false;
        pos_ += 5;
        return true;
    }
    return false;
}

inline bool BuildingLoader::try_parse_array_open() {
    skip_whitespace();
    if (peek_char() == '[') {
        next_char();
        return true;
    }
    return false;
}

inline bool BuildingLoader::try_parse_array_close() {
    skip_whitespace();
    if (peek_char() == ']') {
        next_char();
        return true;
    }
    return false;
}

inline bool BuildingLoader::try_parse_object_open() {
    skip_whitespace();
    if (peek_char() == '{') {
        next_char();
        return true;
    }
    return false;
}

inline bool BuildingLoader::try_parse_object_close() {
    skip_whitespace();
    if (peek_char() == '}') {
        next_char();
        return true;
    }
    return false;
}

inline bool BuildingLoader::try_parse_comma() {
    skip_whitespace();
    if (peek_char() == ',') {
        next_char();
        return true;
    }
    return false;
}

inline bool BuildingLoader::try_parse_colon() {
    skip_whitespace();
    if (peek_char() == ':') {
        next_char();
        return true;
    }
    return false;
}

// =============================================================================
// Building Structure Parsing
// =============================================================================

inline bool BuildingLoader::parse_name(std::string& name) {
    return try_parse_string(name);
}

inline bool BuildingLoader::parse_floors(std::vector<std::pair<uint32, Floor>>& floors) {
    if (!try_parse_array_open()) {
        add_error("floors", "Expected '['", ErrorCode::BuildingInvalid);
        return false;
    }

    while (true) {
        skip_whitespace();

        if (peek_char() == ']') {
            next_char();
            break;
        }

        Floor floor;
        if (!parse_floor(floor)) {
            return false;
        }

        floors.emplace_back(floor.level(), std::move(floor));

        skip_whitespace();
        if (peek_char() == ',') {
            next_char();
        }
    }

    return true;
}

inline bool BuildingLoader::parse_floor(Floor& floor) {
    if (!try_parse_object_open()) {
        add_error("floors[]", "Expected '{'", ErrorCode::BuildingInvalid);
        return false;
    }

    bool has_level = false;
    int32 level_value = 0;
    float32 height_value = schema::DEFAULT_FLOOR_HEIGHT;

    while (true) {
        skip_whitespace();

        if (peek_char() == '}') {
            next_char();
            break;
        }

        std::string key;
        if (!try_parse_string(key)) {
            add_error("floors[].key", "Expected string key", ErrorCode::BuildingInvalid);
            return false;
        }

        skip_whitespace();
        if (!try_parse_colon()) {
            add_error("floors[].colon", "Expected ':'", ErrorCode::BuildingInvalid);
            return false;
        }
        skip_whitespace();

        if (key == "level") {
            if (!try_parse_integer(level_value)) {
                add_error("floors[].level", "Expected integer", ErrorCode::BuildingInvalid);
                return false;
            }
            has_level = true;
        } else if (key == "height") {
            if (!try_parse_number(height_value)) {
                add_error("floors[].height", "Expected number", ErrorCode::BuildingInvalid);
                return false;
            }
        } else if (key == "rooms") {
            if (!parse_rooms(floor)) {
                return false;
            }
        } else if (key == "doors") {
            if (!parse_doors(floor)) {
                return false;
            }
        } else {
            // Skip unknown field
            // In production, handle properly
        }

        skip_whitespace();

        if (peek_char() == ',') {
            next_char();
        } else if (peek_char() == '}') {
            next_char();
            break;
        }
    }

    if (!has_level) {
        add_error("floors[].level", "Missing required field", ErrorCode::BuildingInvalid);
        return false;
    }

    floor.set_level(static_cast<uint32>(level_value));
    floor.set_height(height_value);

    return true;
}

inline bool BuildingLoader::parse_rooms(Floor& floor) {
    if (!try_parse_array_open()) {
        add_error("floors[].rooms", "Expected '['", ErrorCode::BuildingInvalid);
        return false;
    }

    RoomId next_room_id = 0;

    while (true) {
        skip_whitespace();

        if (peek_char() == ']') {
            next_char();
            break;
        }

        Room room;
        room.id = next_room_id++;
        if (!parse_room(floor, room)) {
            return false;
        }

        floor.add_room(std::move(room));

        skip_whitespace();
        if (peek_char() == ',') {
            next_char();
        }
    }

    return true;
}

inline bool BuildingLoader::parse_room(Floor& floor, Room& room) {
    (void)floor;

    if (!try_parse_object_open()) {
        add_error("floors[].rooms[]", "Expected '{'", ErrorCode::BuildingInvalid);
        return false;
    }

    bool has_geometry = false;
    bool has_capacity = false;
    bool has_id = false;

    while (true) {
        skip_whitespace();

        if (peek_char() == '}') {
            next_char();
            break;
        }

        std::string key;
        if (!try_parse_string(key)) {
            return false;
        }

        skip_whitespace();
        if (!try_parse_colon()) {
            return false;
        }
        skip_whitespace();

        if (key == "id") {
            int32 id_value;
            if (!try_parse_integer(id_value)) {
                return false;
            }
            room.id = static_cast<RoomId>(id_value);
            has_id = true;
        } else if (key == "name") {
            if (!try_parse_string(room.name)) {
                return false;
            }
        } else if (key == "geometry") {
            if (!parse_geometry(room.geometry)) {
                return false;
            }
            has_geometry = true;
        } else if (key == "capacity") {
            int32 cap;
            if (!try_parse_integer(cap)) {
                return false;
            }
            room.capacity = static_cast<uint32>(cap);
            has_capacity = true;
        }

        skip_whitespace();

        if (peek_char() == ',') {
            next_char();
        } else if (peek_char() == '}') {
            next_char();
            break;
        }
    }

    if (!has_geometry) {
        add_error("floors[].rooms[].geometry", "Missing required field", ErrorCode::BuildingInvalid);
        return false;
    }

    return true;
}

inline bool BuildingLoader::parse_geometry(geometry::Polygon& polygon) {
    if (!try_parse_array_open()) {
        return false;
    }

    std::vector<Vec2> vertices;

    while (true) {
        skip_whitespace();

        if (peek_char() == ']') {
            next_char();
            break;
        }

        // Each vertex is [x, y]
        if (!try_parse_array_open()) {
            return false;
        }

        float32 x, y;
        if (!try_parse_number(x) || !try_parse_number(y)) {
            return false;
        }

        vertices.push_back(Vec2(x, y));

        if (!try_parse_array_close()) {
            return false;
        }

        skip_whitespace();
        if (peek_char() == ',') {
            next_char();
        }
    }

    polygon = geometry::Polygon(vertices);
    return true;
}

inline bool BuildingLoader::parse_doors(Floor& floor) {
    if (!try_parse_array_open()) {
        return false;
    }

    DoorId next_door_id = 0;

    while (true) {
        skip_whitespace();

        if (peek_char() == ']') {
            next_char();
            break;
        }

        Door door;
        door.id = next_door_id++;
        if (!parse_door(floor, door)) {
            return false;
        }

        floor.add_door(std::move(door));

        skip_whitespace();
        if (peek_char() == ',') {
            next_char();
        }
    }

    return true;
}

inline bool BuildingLoader::parse_door(Floor& floor, Door& door) {
    (void)floor;

    if (!try_parse_object_open()) {
        return false;
    }

    float32 width = schema::DEFAULT_DOOR_WIDTH;
    Vec2 point_a(0.0f, 0.0f);
    Vec2 point_b(1.0f, 0.0f);
    bool has_points = false;

    while (true) {
        skip_whitespace();

        if (peek_char() == '}') {
            next_char();
            break;
        }

        std::string key;
        if (!try_parse_string(key)) {
            return false;
        }

        skip_whitespace();
        if (!try_parse_colon()) {
            return false;
        }
        skip_whitespace();

        if (key == "room_a") {
            int32 room_id;
            if (!try_parse_integer(room_id)) {
                return false;
            }
            door.room_a = static_cast<RoomId>(room_id);
        } else if (key == "room_b") {
            int32 room_id;
            if (!try_parse_integer(room_id)) {
                return false;
            }
            door.room_b = static_cast<RoomId>(room_id);
        } else if (key == "width") {
            if (!try_parse_number(width)) {
                return false;
            }
            door.width = width;
        } else if (key == "is_exit") {
            if (!try_parse_boolean(door.is_exit)) {
                return false;
            }
        } else if (key == "points") {
            if (!try_parse_array_open()) {
                return false;
            }

            float32 x0, y0, x1, y1;
            if (!try_parse_number(x0) || !try_parse_number(y0)) {
                return false;
            }
            if (!try_parse_number(x1) || !try_parse_number(y1)) {
                return false;
            }

            if (!try_parse_array_close()) {
                return false;
            }

            point_a = Vec2(x0, y0);
            point_b = Vec2(x1, y1);
            has_points = true;
        }

        skip_whitespace();

        if (peek_char() == ',') {
            next_char();
        } else if (peek_char() == '}') {
            next_char();
            break;
        }
    }

    door.line = geometry::Line(point_a, point_b);

    if (!has_points) {
        // Use center of connected rooms if no points specified
        // Simplified: just set default door
    }

    return true;
}

inline bool BuildingLoader::parse_stairwells(Floor& floor) {
    if (!try_parse_array_open()) {
        return true;  // Optional field
    }

    if (peek_char() == ']') {
        next_char();
        return true;
    }

    while (true) {
        Stairwell stairwell;
        if (!parse_stairwell(stairwell)) {
            return false;
        }

        floor.add_stairwell(std::move(stairwell));

        skip_whitespace();
        if (peek_char() == ',') {
            next_char();
        } else {
            break;
        }
    }

    if (!try_parse_array_close()) {
        return false;
    }

    return true;
}

inline bool BuildingLoader::parse_stairwell(Stairwell& stairwell) {
    if (!try_parse_object_open()) {
        return false;
    }

    while (true) {
        skip_whitespace();

        if (peek_char() == '}') {
            next_char();
            break;
        }

        std::string key;
        if (!try_parse_string(key)) {
            return false;
        }

        skip_whitespace();
        if (!try_parse_colon()) {
            return false;
        }
        skip_whitespace();

        if (key == "levels") {
            if (!try_parse_array_open()) {
                return false;
            }

            while (true) {
                skip_whitespace();

                if (peek_char() == ']') {
                    next_char();
                    break;
                }

                int32 level;
                if (!try_parse_integer(level)) {
                    return false;
                }
                stairwell.levels.push_back(static_cast<uint32>(level));

                skip_whitespace();
                if (peek_char() == ',') {
                    next_char();
                }
            }
        }

        skip_whitespace();

        if (peek_char() == ',') {
            next_char();
        } else if (peek_char() == '}') {
            next_char();
            break;
        }
    }

    return true;
}

inline void BuildingLoader::add_error(const std::string& path, const std::string& message, ErrorCode code) {
    errors_.emplace_back(path, message, code);
}

}  // namespace evacsim
