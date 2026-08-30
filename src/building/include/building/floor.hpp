// =============================================================================
// EVAC-SIM: Floor Level
// =============================================================================
//
// This file provides the Floor class representing a single floor level in a building.
// Each floor has:
//   - Level number (0 = ground floor)
//   - Height (meters, floor-to-floor distance)
//   - Collection of rooms
//   - Doors connecting rooms on this floor
//
// =============================================================================

#pragma once

#include <evac-sim/types.hpp>
#include <building/geometry.hpp>
#include <vector>
#include <string>
#include <optional>

namespace evacsim {

// =============================================================================
// Room Identifier
// =============================================================================

using RoomId = uint32;
constexpr RoomId INVALID_ROOM_ID = 0xFFFFFFFF;

// =============================================================================
// Door Identifier
// =============================================================================

using DoorId = uint32;
constexpr DoorId INVALID_DOOR_ID = 0xFFFFFFFF;

// =============================================================================
// Stairwell Identifier
// =============================================================================

using StairwellId = uint32;
constexpr StairwellId INVALID_STAIRWELL_ID = 0xFFFFFFFF;

// =============================================================================
// Room
// =============================================================================

struct Room {
    RoomId id = INVALID_ROOM_ID;
    std::string name;
    geometry::Polygon geometry;
    uint32 capacity = 0;  // Maximum occupancy (persons)

    // Doors connected to this room (indices into building door list)
    std::vector<DoorId> door_ids;

    // Room properties
    enum class Type : uint8 {
        GENERAL = 0,      // General occupancy
        CORRIDOR = 1,    // Corridor (higher density)
        STAIRCASE = 2,   // Part of staircase
        LOBBY = 3,       // Lobby/entry
        EXIT = 4          // Exit discharge
    };
    Type type = Type::GENERAL;

    // Computed properties
    float32 area() const { return geometry.area(); }
    float32 perimeter() const { return geometry.perimeter(); }
    Vec2 centroid() const { return geometry.centroid(); }

    bool is_valid() const {
        return id != INVALID_ROOM_ID && geometry.is_valid();
    }
};

// =============================================================================
// Door
// =============================================================================

struct Door {
    DoorId id = INVALID_DOOR_ID;
    std::string name;

    // Connected rooms
    RoomId room_a = INVALID_ROOM_ID;
    RoomId room_b = INVALID_ROOM_ID;

    // Door geometry (line segment)
    geometry::Line line;

    // Door properties
    float32 width = 0.9f;  // meters [P1] - standard door width
    bool is_exit = false;   // Leads outside building
    bool is_stair = false;  // Part of staircase (connects floors)

    // For stairs: which stairwell this door belongs to
    StairwellId stairwell_id = INVALID_STAIRWELL_ID;

    // For stairs: which floor level this door is on
    uint32 level = 0;

    // Computed properties
    float32 effective_width() const {
        // Effective width = clear width - 2 * boundary layer
        // Source: SFPE Handbook 5th Ed. [P1]
        return std::max(0.0f, width - 2.0f * geometry::BOUNDARY_LAYER_WIDTH);
    }

    bool is_valid() const {
        return id != INVALID_DOOR_ID && width > 0.0f;
    }
};

// =============================================================================
// Stairwell
// =============================================================================

struct Stairwell {
    StairwellId id = INVALID_STAIRWELL_ID;
    std::string name;

    // Stair properties
    float32 width = 1.0f;  // meters
    float32 slope = 0.5f;   // rise/run ratio

    // Connected floors (in order, bottom to top)
    std::vector<uint32> levels;

    // Flow rate (persons per second per meter width)
    // Source: SFPE Handbook 5th Ed. Table 4-6 [P1]
    float32 flow_rate = 0.65f;  // persons/m/s for stairs [P1]

    bool is_valid() const {
        return id != INVALID_STAIRWELL_ID && levels.size() >= 2;
    }
};

// =============================================================================
// Floor
// =============================================================================

class Floor {
public:
    // Level number (0 = ground floor, positive = above ground)
    uint32 level() const { return level_; }
    void set_level(uint32 level) { level_ = level; }

    // Floor height (floor-to-floor distance in meters)
    float32 height() const { return height_; }
    void set_height(float32 h) { height_ = h; }

    // Floor elevation (height from ground to floor level)
    float32 elevation() const { return elevation_; }
    void set_elevation(float32 e) { elevation_ = e; }

    // Room access
    const std::vector<Room>& rooms() const { return rooms_; }
    std::vector<Room>& rooms() { return rooms_; }

    size_t room_count() const { return rooms_.size(); }

    Room* find_room(RoomId id);
    const Room* find_room(RoomId id) const;

    Room* add_room(Room room) {
        rooms_.push_back(std::move(room));
        return &rooms_.back();
    }

    // Door access
    const std::vector<Door>& doors() const { return doors_; }
    std::vector<Door>& doors() { return doors_; }

    size_t door_count() const { return doors_.size(); }

    Door* find_door(DoorId id);
    const Door* find_door(DoorId id) const;

    Door* add_door(Door door) {
        doors_.push_back(std::move(door));
        return &doors_.back();
    }

    // Stairwell access
    const std::vector<Stairwell>& stairwells() const { return stairwells_; }
    std::vector<Stairwell>& stairwells() { return stairwells_; }

    size_t stairwell_count() const { return stairwells_.size(); }

    Stairwell* find_stairwell(StairwellId id);
    const Stairwell* find_stairwell(StairwellId id) const;

    Stairwell* add_stairwell(Stairwell stairwell) {
        stairwells_.push_back(std::move(stairwell));
        return &stairwells_.back();
    }

    // =======================================================================
    // Aggregate computations
    // =======================================================================

    // Total room area on this floor
    float32 total_area() const {
        float32 sum = 0.0f;
        for (const auto& room : rooms_) {
            sum += room.area();
        }
        return sum;
    }

    // Total occupancy on this floor
    uint32 total_occupancy() const {
        uint32 sum = 0;
        for (const auto& room : rooms_) {
            sum += room.capacity;
        }
        return sum;
    }

    // Bounding box of entire floor
    geometry::BoundingBox bounding_box() const {
        if (rooms_.empty()) {
            return geometry::BoundingBox();
        }

        auto bbox = geometry::BoundingBox::from_polygon(rooms_[0].geometry);
        for (size_t i = 1; i < rooms_.size(); ++i) {
            auto room_bbox = geometry::BoundingBox::from_polygon(rooms_[i].geometry);
            bbox.min_pt.x = std::min(bbox.min_pt.x, room_bbox.min_pt.x);
            bbox.min_pt.y = std::min(bbox.min_pt.y, room_bbox.min_pt.y);
            bbox.max_pt.x = std::max(bbox.max_pt.x, room_bbox.max_pt.x);
            bbox.max_pt.y = std::max(bbox.max_pt.y, room_bbox.max_pt.y);
        }
        return bbox;
    }

    // Find room containing a point
    Room* room_at(const Vec2& point);
    const Room* room_at(const Vec2& point) const;

    // Find door at a point (within tolerance)
    Door* door_at(const Vec2& point, float32 tolerance = 0.1f);
    const Door* door_at(const Vec2& point, float32 tolerance = 0.1f) const;

    // =======================================================================
    // Validation
    // =======================================================================

    bool is_valid() const {
        // Must have at least one room
        if (rooms_.empty()) return false;

        // All rooms must be valid
        for (const auto& room : rooms_) {
            if (!room.is_valid()) return false;
        }

        return true;
    }

private:
    uint32 level_ = 0;
    float32 height_ = 3.0f;  // Default 3m floor height [P1]
    float32 elevation_ = 0.0f;  // Elevation from ground

    std::vector<Room> rooms_;
    std::vector<Door> doors_;
    std::vector<Stairwell> stairwells_;
};

// =============================================================================
// Inline implementations
// =============================================================================

inline Room* Floor::find_room(RoomId id) {
    for (auto& room : rooms_) {
        if (room.id == id) return &room;
    }
    return nullptr;
}

inline const Room* Floor::find_room(RoomId id) const {
    for (const auto& room : rooms_) {
        if (room.id == id) return &room;
    }
    return nullptr;
}

inline Door* Floor::find_door(DoorId id) {
    for (auto& door : doors_) {
        if (door.id == id) return &door;
    }
    return nullptr;
}

inline const Door* Floor::find_door(DoorId id) const {
    for (const auto& door : doors_) {
        if (door.id == id) return &door;
    }
    return nullptr;
}

inline Stairwell* Floor::find_stairwell(StairwellId id) {
    for (auto& stairwell : stairwells_) {
        if (stairwell.id == id) return &stairwell;
    }
    return nullptr;
}

inline const Stairwell* Floor::find_stairwell(StairwellId id) const {
    for (const auto& stairwell : stairwells_) {
        if (stairwell.id == id) return &stairwell;
    }
    return nullptr;
}

inline Room* Floor::room_at(const Vec2& point) {
    geometry::Point p(point);
    for (auto& room : rooms_) {
        if (room.geometry.contains(p)) {
            return &room;
        }
    }
    return nullptr;
}

inline const Room* Floor::room_at(const Vec2& point) const {
    geometry::Point p(point);
    for (const auto& room : rooms_) {
        if (room.geometry.contains(p)) {
            return &room;
        }
    }
    return nullptr;
}

inline Door* Floor::door_at(const Vec2& point, float32 tolerance) {
    geometry::Point p(point);
    for (auto& door : doors_) {
        if (door.line.distance_to(p) <= tolerance) {
            return &door;
        }
    }
    return nullptr;
}

inline const Door* Floor::door_at(const Vec2& point, float32 tolerance) const {
    geometry::Point p(point);
    for (const auto& door : doors_) {
        if (door.line.distance_to(p) <= tolerance) {
            return &door;
        }
    }
    return nullptr;
}

}  // namespace evacsim
