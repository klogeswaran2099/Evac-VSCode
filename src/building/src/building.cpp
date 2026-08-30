// =============================================================================
// EVAC-SIM: Building Module
// =============================================================================

#include "building/building.hpp"
#include <spdlog/spdlog.h>

namespace evacsim {

// =============================================================================
// Room implementation
// =============================================================================

Room::Room(const std::string& name, float area_m2_val, uint32_t floor_id_val)
    : area_m2(area_m2_val), floor_id_(floor_id_val), name_(name) {}

// =============================================================================
// Floor implementation
// =============================================================================

Floor::Floor(uint32_t id, float z_elevation)
    : id_(id), z_elevation_(z_elevation) {}

uint32_t Floor::id() const { return id_; }
float Floor::z_elevation() const { return z_elevation_; }
const std::vector<Room>& Floor::rooms() const { return rooms_; }
void Floor::add_room(Room room) { rooms_.push_back(room); }
const std::vector<Stairwell>& Floor::stairwells() const { return stairwells_; }
void Floor::add_stairwell(const Stairwell& sw) { stairwells_.push_back(sw); }

float Floor::total_area() const {
    float area = 0.0f;
    for (const auto& room : rooms_) {
        area += room.area_m2;  // Direct access to public member
    }
    return area;
}

// =============================================================================
// Stairwell implementation
// =============================================================================

Stairwell::Stairwell(uint32_t id, uint32_t from_floor, uint32_t to_floor, float width_m)
    : id_(id), from_floor_(from_floor), to_floor_(to_floor), width_m_(width_m) {}

uint32_t Stairwell::id() const { return id_; }
uint32_t Stairwell::from_floor() const { return from_floor_; }
uint32_t Stairwell::to_floor() const { return to_floor_; }
float Stairwell::width_m() const { return width_m_; }

// =============================================================================
// Building implementation
// =============================================================================

Building::Building() = default;
Building::~Building() = default;

std::optional<Building::LoadResult> Building::load_from_file(const std::string& filename) {
    SPDLOG_INFO("Loading building from: {}", filename);
    LoadResult result;
    result.success = false;
    result.error_message = "Phase 1 stub";
    return result;
}

void Building::add_floor(const Floor& floor) {
    floors_[floor.id()] = floor;
}

std::optional<Floor> Building::get_floor(uint32_t floor_id) const {
    auto it = floors_.find(floor_id);
    if (it != floors_.end()) return it->second;
    return std::nullopt;
}

const std::unordered_map<uint32_t, Floor>& Building::all_floors() const {
    return floors_;
}

bool Building::has_exit_on_floor(uint32_t floor_id) const {
    auto floor = get_floor(floor_id);
    if (!floor) return false;
    for (const auto& room : floor->rooms()) {
        for (const auto& door : room.doors()) {
            if (door.is_exit) return true;
        }
    }
    return false;
}

std::vector<Room> Building::rooms_on_floor(uint32_t floor_id) const {
    auto floor = get_floor(floor_id);
    if (!floor) return {};
    return floor->rooms();
}

std::vector<Door> Building::exits_on_floor(uint32_t floor_id) const {
    std::vector<Door> exits;
    auto floor = get_floor(floor_id);
    if (!floor) return exits;
    for (const auto& room : floor->rooms()) {
        for (const auto& door : room.doors()) {
            if (door.is_exit) exits.push_back(door);
        }
    }
    return exits;
}

bool Building::validate() const {
    return !floors_.empty();
}

std::string Building::validation_errors() const {
    if (floors_.empty()) return "Building has no floors";
    return "";
}

Vec2 Building::floor_to_world(uint32_t, const Vec2& local) const {
    return local;
}

Vec2 Building::world_to_floor(uint32_t, const Vec2& world) const {
    return world;
}

void Building::add_stairwell(const Stairwell& sw) {
    stairwells_[sw.id()] = sw;
}

std::optional<Stairwell> Building::get_stairwell(uint32_t id) const {
    auto it = stairwells_.find(id);
    if (it != stairwells_.end()) return it->second;
    return std::nullopt;
}

const std::unordered_map<uint32_t, Stairwell>& Building::all_stairwells() const {
    return stairwells_;
}

std::vector<Room> Building::egress_order(uint32_t floor_id) const {
    return rooms_on_floor(floor_id);
}

float Building::total_egress_capacity() const {
    float total = 0.0f;
    for (const auto& pair : floors_) {
        for (const auto& exit : exits_on_floor(pair.first)) {
            total += exit.width_m;
        }
    }
    return total;
}

std::string Building::summary() const {
    return "Building: " + std::to_string(floors_.size()) + " floors";
}

// =============================================================================
// Geometry functions
// =============================================================================

BoundingBox merge_bounds(const BoundingBox& a, const BoundingBox& b) {
    return BoundingBox{
        Vec2(std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y)),
        Vec2(std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y))
    };
}

bool point_in_bounds(const Vec2& p, const BoundingBox& bounds) {
    return p.x >= bounds.min.x && p.x <= bounds.max.x &&
           p.y >= bounds.min.y && p.y <= bounds.max.y;
}

float distance_to_bounds(const Vec2& p, const BoundingBox& bounds) {
    float dx = 0.0f, dy = 0.0f;
    if (p.x < bounds.min.x) dx = bounds.min.x - p.x;
    else if (p.x > bounds.max.x) dx = p.x - bounds.max.x;
    if (p.y < bounds.min.y) dy = bounds.min.y - p.y;
    else if (p.y > bounds.max.y) dy = p.y - bounds.max.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace evacsim
