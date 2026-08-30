// =============================================================================
// EVAC-SIM: Building Model
// =============================================================================
//
// This file provides the Building class representing an entire building.
// A Building contains:
//   - Collection of floors (by level number)
//   - Egress graph (rooms connected by doors)
//   - Reachability verification (all rooms connected to exit)
//
// The building model is the core data structure for evacuation simulation.
//
// =============================================================================

#pragma once

#include <evac-sim/types.hpp>
#include <building/floor.hpp>
#include <building/geometry.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace evacsim {

// =============================================================================
// Building
// =============================================================================

class Building {
public:
    Building() = default;

    // =======================================================================
    // Metadata
    // =======================================================================

    const std::string& name() const { return name_; }
    void set_name(const std::string& name) { name_ = name; }

    const std::string& description() const { return description_; }
    void set_description(const std::string& desc) { description_ = desc; }

    // =======================================================================
    // Floor access
    // =======================================================================

    // Get floor by level number
    Floor* floor(uint32 level);
    const Floor* floor(uint32 level) const;

    // Get all floors
    const std::unordered_map<uint32, Floor>& floors() const { return floors_; }
    std::unordered_map<uint32, Floor>& floors() { return floors_; }

    // Add a floor
    Floor* add_floor(uint32 level, float32 height = 3.0f);

    // Check if floor exists
    bool has_floor(uint32 level) const {
        return floors_.find(level) != floors_.end();
    }

    // Get number of floors
    size_t floor_count() const { return floors_.size(); }

    // Get min/max floor levels
    uint32 min_level() const;
    uint32 max_level() const;

    // =======================================================================
    // Room access (global)
    // =======================================================================

    Room* room(RoomId id);
    const Room* room(RoomId id) const;

    std::vector<Room*> all_rooms();
    std::vector<const Room*> all_rooms() const;

    size_t room_count() const {
        size_t total = 0;
        for (const auto& [level, floor] : floors_) {
            total += floor.room_count();
        }
        return total;
    }

    // =======================================================================
    // Door access (global)
    // =======================================================================

    Door* door(DoorId id);
    const Door* door(DoorId id) const;

    std::vector<Door*> all_doors();
    std::vector<const Door*> all_doors() const;

    size_t door_count() const {
        size_t total = 0;
        for (const auto& [level, floor] : floors_) {
            total += floor.door_count();
        }
        return total;
    }

    // =======================================================================
    // Exit doors
    // =======================================================================

    const std::vector<DoorId>& exit_doors() const { return exit_door_ids_; }
    size_t exit_door_count() const { return exit_door_ids_.size(); }

    Door* exit_door(DoorId id);
    const Door* exit_door(DoorId id) const;

    void add_exit_door(DoorId id);

    // =======================================================================
    // Stairwell access (global)
    // =======================================================================

    Stairwell* stairwell(StairwellId id);
    const Stairwell* stairwell(StairwellId id) const;

    std::vector<Stairwell*> all_stairwells();
    std::vector<const Stairwell*> all_stairwells() const;

    size_t stairwell_count() const { return stairwell_id_map_.size(); }

    // =======================================================================
    // Aggregate computations
    // =======================================================================

    // Total building area (m²)
    float32 total_area() const {
        float32 sum = 0.0f;
        for (const auto& [level, floor] : floors_) {
            sum += floor.total_area();
        }
        return sum;
    }

    // Total building occupancy (persons)
    uint32 total_occupancy() const {
        uint32 sum = 0;
        for (const auto& [level, floor] : floors_) {
            sum += floor.total_occupancy();
        }
        return sum;
    }

    // Total height (ground to top floor)
    float32 total_height() const;

    // Building bounding box (all floors)
    geometry::BoundingBox bounding_box() const;

    // =======================================================================
    // Egress graph
    // =======================================================================

    // Build adjacency list for egress graph
    // Key: room ID, Value: list of connected room IDs
    std::unordered_map<RoomId, std::vector<RoomId>> egress_graph() const;

    // Check if two rooms are connected (directly or indirectly)
    bool are_rooms_connected(RoomId a, RoomId b) const;

    // Get path from room to nearest exit (BFS)
    std::vector<RoomId> path_to_exit(RoomId start) const;

    // =======================================================================
    // Reachability verification (FMEA-06)
    // =======================================================================

    // Check if all rooms are reachable from all other rooms
    bool is_connected() const;

    // Check if all rooms can reach at least one exit
    bool all_rooms_can_exit() const;

    // Get list of rooms that cannot reach any exit
    std::vector<RoomId> unreachable_rooms() const;

    // Detailed reachability report
    struct ReachabilityReport {
        bool all_connected = true;
        bool all_can_exit = true;
        std::vector<RoomId> disconnected_rooms;
        std::vector<RoomId> cannot_exit_rooms;
        std::string message;
    };
    ReachabilityReport reachability_report() const;

    // =======================================================================
    // Coordinate system
    // =======================================================================

    // Convert world coordinates to floor-relative coordinates
    Vec2 world_to_floor(uint32 level, const Vec2& world_pos) const;

    // Convert floor-relative coordinates to world coordinates
    Vec2 floor_to_world(uint32 level, const Vec2& floor_pos) const;

    // Get elevation of a floor level
    float32 elevation_of(uint32 level) const;

    // =======================================================================
    // Validation
    // =======================================================================

    bool is_valid() const;

    // Validation with detailed error report
    struct ValidationResult {
        bool valid = true;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
    };
    ValidationResult validate() const;

private:
    std::string name_;
    std::string description_;

    // Floors by level number
    std::unordered_map<uint32, Floor> floors_;

    // Room lookup by ID (across all floors)
    std::unordered_map<RoomId, std::pair<uint32, RoomId>> room_location_;
    std::unordered_map<RoomId, Room*> room_ptr_map_;

    // Door lookup by ID (across all floors)
    std::unordered_map<DoorId, std::pair<uint32, DoorId>> door_location_;
    std::unordered_map<DoorId, Door*> door_ptr_map_;

    // Stairwell lookup
    std::unordered_map<StairwellId, Stairwell*> stairwell_ptr_map_;

    // Exit doors (subset of all doors)
    std::vector<DoorId> exit_door_ids_;

    // Compute room pointer maps
    void rebuild_room_maps();
    void rebuild_door_maps();
    void rebuild_stairwell_maps();
};

// =============================================================================
// Inline implementations
// =============================================================================

inline Floor* Building::floor(uint32 level) {
    auto it = floors_.find(level);
    return it != floors_.end() ? &it->second : nullptr;
}

inline const Floor* Building::floor(uint32 level) const {
    auto it = floors_.find(level);
    return it != floors_.end() ? &it->second : nullptr;
}

inline Floor* Building::add_floor(uint32 level, float32 height) {
    Floor floor;
    floor.set_level(level);
    floor.set_height(height);

    // Calculate elevation based on lower floors
    float32 elevation = 0.0f;
    for (uint32 l = 0; l < level; ++l) {
        if (has_floor(l)) {
            elevation += floor(l)->height();
        } else {
            elevation += height;  // Assume standard height
        }
    }
    floor.set_elevation(elevation);

    auto [it, inserted] = floors_.emplace(level, std::move(floor));
    if (inserted) {
        rebuild_room_maps();
        rebuild_door_maps();
        rebuild_stairwell_maps();
        return &it->second;
    }
    return nullptr;
}

inline uint32 Building::min_level() const {
    if (floors_.empty()) return 0;
    return floors_.begin()->first;
}

inline uint32 Building::max_level() const {
    if (floors_.empty()) return 0;
    return floors_.rbegin()->first;
}

inline Room* Building::room(RoomId id) {
    auto it = room_ptr_map_.find(id);
    return it != room_ptr_map_.end() ? it->second : nullptr;
}

inline const Room* Building::room(RoomId id) const {
    auto it = room_ptr_map_.find(id);
    return it != room_ptr_map_.end() ? it->second : nullptr;
}

inline Door* Building::door(DoorId id) {
    auto it = door_ptr_map_.find(id);
    return it != door_ptr_map_.end() ? it->second : nullptr;
}

inline const Door* Building::door(DoorId id) const {
    auto it = door_ptr_map_.find(id);
    return it != door_ptr_map_.end() ? it->second : nullptr;
}

inline Stairwell* Building::stairwell(StairwellId id) {
    auto it = stairwell_ptr_map_.find(id);
    return it != stairwell_ptr_map_.end() ? it->second : nullptr;
}

inline const Stairwell* Building::stairwell(StairwellId id) const {
    auto it = stairwell_ptr_map_.find(id);
    return it != stairwell_ptr_map_.end() ? it->second : nullptr;
}

inline Door* Building::exit_door(DoorId id) {
    for (auto did : exit_door_ids_) {
        if (did == id) return door(id);
    }
    return nullptr;
}

inline const Door* Building::exit_door(DoorId id) const {
    for (auto did : exit_door_ids_) {
        if (did == id) return door(id);
    }
    return nullptr;
}

inline void Building::add_exit_door(DoorId id) {
    if (door(id)) {
        exit_door_ids_.push_back(id);
    }
}

inline Vec2 Building::world_to_floor(uint32 level, const Vec2& world_pos) const {
    float32 elevation = elevation_of(level);
    return Vec2(world_pos.x, world_pos.y - elevation);
}

inline Vec2 Building::floor_to_world(uint32 level, const Vec2& floor_pos) const {
    float32 elevation = elevation_of(level);
    return Vec2(floor_pos.x, floor_pos.y + elevation);
}

inline float32 Building::elevation_of(uint32 level) const {
    float32 elevation = 0.0f;
    for (uint32 l = 0; l < level; ++l) {
        if (has_floor(l)) {
            elevation += floor(l)->height();
        }
    }
    return elevation;
}

}  // namespace evacsim
