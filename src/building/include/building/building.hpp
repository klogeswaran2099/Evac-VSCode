// =============================================================================
// EVAC-SIM: Building Module Header
// =============================================================================

#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>

namespace evacsim {

// Forward declarations
class Floor;
class Room;
class Stairwell;

// =============================================================================
// Door
// =============================================================================

struct Door {
    float width_m = 1.0f;
    bool is_exit = false;
    
    Door() = default;
    Door(float w, bool exit) : width_m(w), is_exit(exit) {}
    
    float flow_capacity() const;
};

// =============================================================================
// Room
// =============================================================================

class Room {
public:
    Room() = default;
    Room(const std::string& name, float area_m2, uint32_t floor_id);
    
    const std::string& name() const { return name_; }
    uint32_t floor_id() const { return floor_id_; }
    const std::vector<Door>& doors() const { return doors_; }
    void add_door(Door door) { doors_.push_back(door); }
    
    // Public members for Phase 1
    float area_m2 = 0.0f;
    
private:
    std::string name_;
    uint32_t floor_id_ = 0;
    std::vector<Door> doors_;
};

// =============================================================================
// Floor
// =============================================================================

class Floor {
public:
    Floor() = default;
    Floor(uint32_t id, float z_elevation);
    
    uint32_t id() const;
    float z_elevation() const;
    const std::vector<Room>& rooms() const;
    void add_room(Room room);
    const std::vector<Stairwell>& stairwells() const;
    void add_stairwell(const Stairwell& stairwell);
    float total_area() const;
    
private:
    uint32_t id_ = 0;
    float z_elevation_ = 0.0f;
    std::vector<Room> rooms_;
    std::vector<Stairwell> stairwells_;
};

// =============================================================================
// Stairwell
// =============================================================================

class Stairwell {
public:
    Stairwell() = default;
    Stairwell(uint32_t id, uint32_t from_floor, uint32_t to_floor, float width_m);
    
    uint32_t id() const;
    uint32_t from_floor() const;
    uint32_t to_floor() const;
    float width_m() const;
    
private:
    uint32_t id_ = 0;
    uint32_t from_floor_ = 0;
    uint32_t to_floor_ = 0;
    float width_m_ = 1.0f;
};

// =============================================================================
// Building
// =============================================================================

class Building {
public:
    struct LoadResult {
        bool success = false;
        std::string error_message;
    };
    
    Building();
    ~Building();
    
    std::optional<LoadResult> load_from_file(const std::string& filename);
    
    void add_floor(const Floor& floor);
    std::optional<Floor> get_floor(uint32_t floor_id) const;
    const std::unordered_map<uint32_t, Floor>& all_floors() const;
    
    bool has_exit_on_floor(uint32_t floor_id) const;
    std::vector<Room> rooms_on_floor(uint32_t floor_id) const;
    std::vector<Door> exits_on_floor(uint32_t floor_id) const;
    
    bool validate() const;
    std::string validation_errors() const;
    
    Vec2 floor_to_world(uint32_t floor_id, const Vec2& local) const;
    Vec2 world_to_floor(uint32_t floor_id, const Vec2& world) const;
    
    void add_stairwell(const Stairwell& sw);
    std::optional<Stairwell> get_stairwell(uint32_t id) const;
    const std::unordered_map<uint32_t, Stairwell>& all_stairwells() const;
    
    std::vector<Room> egress_order(uint32_t floor_id) const;
    float total_egress_capacity() const;
    std::string summary() const;
    
private:
    std::unordered_map<uint32_t, Floor> floors_;
    std::unordered_map<uint32_t, Stairwell> stairwells_;
};

// =============================================================================
// BoundingBox
// =============================================================================

struct BoundingBox {
    Vec2 min;
    Vec2 max;
};

// =============================================================================
// Geometry functions
// =============================================================================

BoundingBox merge_bounds(const BoundingBox& a, const BoundingBox& b);
bool point_in_bounds(const Vec2& p, const BoundingBox& bounds);
float distance_to_bounds(const Vec2& p, const BoundingBox& bounds);

} // namespace evacsim
