// =============================================================================
// EVAC-SIM: Building Model Implementation (Simplified for Phase 1)
//
// This is a minimal implementation to satisfy the build. Full implementation
// will be done in Phase 2.
// =============================================================================

#include <building/building.hpp>
#include <algorithm>
#include <queue>
#include <sstream>

namespace evacsim {

// =============================================================================
// Aggregate computations
// =============================================================================

float32 Building::total_height() const {
    float32 height = 0.0f;
    for (const auto& [level, floor] : floors_) {
        height += floor.height();
    }
    return height;
}

geometry::BoundingBox Building::bounding_box() const {
    if (floors_.empty()) {
        return geometry::BoundingBox();
    }
    Vec2 min_pt(0, 0);
    Vec2 max_pt(0, 0);
    bool first = true;
    for (const auto& [level, floor] : floors_) {
        auto bbox = floor.bounding_box();
        Vec2 world_min = floor_to_world(level, bbox.min_pt);
        Vec2 world_max = floor_to_world(level, bbox.max_pt);
        if (first) {
            min_pt = world_min;
            max_pt = world_max;
            first = false;
        } else {
            min_pt.x = std::min(min_pt.x, world_min.x);
            min_pt.y = std::min(min_pt.y, world_min.y);
            max_pt.x = std::max(max_pt.x, world_max.x);
            max_pt.y = std::max(max_pt.y, world_max.y);
        }
    }
    return geometry::BoundingBox(min_pt, max_pt);
}

// =============================================================================
// Room access
// =============================================================================

std::vector<Room*> Building::all_rooms() {
    std::vector<Room*> result;
    for (auto& [level, floor] : floors_) {
        for (auto& room : floor.rooms()) {
            result.push_back(&room);
        }
    }
    return result;
}

std::vector<const Room*> Building::all_rooms() const {
    std::vector<const Room*> result;
    for (const auto& [level, floor] : floors_) {
        for (const auto& room : floor.rooms()) {
            result.push_back(&room);
        }
    }
    return result;
}

// =============================================================================
// Door access
// =============================================================================

std::vector<Door*> Building::all_doors() {
    std::vector<Door*> result;
    for (auto& [level, floor] : floors_) {
        for (auto& door : floor.doors()) {
            result.push_back(&door);
        }
    }
    return result;
}

std::vector<const Door*> Building::all_doors() const {
    std::vector<const Door*> result;
    for (const auto& [level, floor] : floors_) {
        for (const auto& door : floor.doors()) {
            result.push_back(&door);
        }
    }
    return result;
}

// =============================================================================
// Stairwell access
// =============================================================================

std::vector<Stairwell*> Building::all_stairwells() {
    std::vector<Stairwell*> result;
    for (auto& [level, floor] : floors_) {
        for (auto& sw : floor.stairwells()) {
            result.push_back(&sw);
        }
    }
    return result;
}

std::vector<const Stairwell*> Building::all_stairwells() const {
    std::vector<const Stairwell*> result;
    for (const auto& [level, floor] : floors_) {
        for (const auto& sw : floor.stairwells()) {
            result.push_back(&sw);
        }
    }
    return result;
}

// =============================================================================
// Validation
// =============================================================================

bool Building::is_valid() const {
    if (floors_.empty()) return false;
    for (const auto& [level, floor] : floors_) {
        if (!floor.is_valid()) return false;
    }
    return true;
}

// =============================================================================
// Coordinate transformation
// =============================================================================

Vec2 Building::floor_to_world(uint32 level, const Vec2& floor_pt) const {
    float32 z = 0.0f;
    for (uint32 l = 0; l < level; ++l) {
        auto* f = floor(l);
        if (f) z += f->height();
    }
    return Vec2(floor_pt.x, floor_pt.y + z);
}

Vec2 Building::world_to_floor(uint32 level, const Vec2& world_pt) const {
    float32 z = 0.0f;
    for (uint32 l = 0; l < level; ++l) {
        auto* f = floor(l);
        if (f) z += f->height();
    }
    return Vec2(world_pt.x, world_pt.y - z);
}

// =============================================================================
// Reachability
// =============================================================================

std::unordered_map<RoomId, std::vector<RoomId>> Building::egress_graph() const {
    std::unordered_map<RoomId, std::vector<RoomId>> graph;
    // Simplified: will be implemented in Phase 2
    return graph;
}

bool Building::are_rooms_connected(RoomId a, RoomId b) const {
    // Simplified: will be implemented in Phase 2
    return false;
}

std::vector<RoomId> Building::unreachable_rooms() const {
    return {};
}

bool Building::all_rooms_reachable() const {
    return true;
}

// =============================================================================
// Map helpers
// =============================================================================

void Building::rebuild_room_maps() {
    // Simplified: will be implemented in Phase 2
}

void Building::rebuild_door_maps() {
    // Simplified: will be implemented in Phase 2
}

void Building::rebuild_stairwell_maps() {
    // Simplified: will be implemented in Phase 2
}

std::pair<uint32, RoomId> Building::find_room_location(RoomId id) const {
    return {0, INVALID_ROOM_ID};
}

}  // namespace evacsim
