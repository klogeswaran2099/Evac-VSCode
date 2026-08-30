// =============================================================================
// EVAC-SIM: Building Model Implementation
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
    uint32 min_l = min_level();
    uint32 max_l = max_level();
    for (uint32 l = min_l; l <= max_l; ++l) {
        if (has_floor(l)) {
            height += floor(l)->height();
        }
    }
    return height;
}

geometry::BoundingBox Building::bounding_box() const {
    if (floors_.empty()) {
        return geometry::BoundingBox();
    }

    bool first = true;
    Vec2 min_pt(0, 0);
    Vec2 max_pt(0, 0);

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
// Room and Door access
// =============================================================================

std::vector<Room*> Building::all_rooms() {
    std::vector<Room*> result;
    result.reserve(room_count());
    for (const auto& [level, floor] : floors_) {
        for (auto& room : floor.rooms()) {
            result.push_back(&room);
        }
    }
    return result;
}

std::vector<const Room*> Building::all_rooms() const {
    std::vector<const Room*> result;
    result.reserve(room_count());
    for (const auto& [level, floor] : floors_) {
        for (const auto& room : floor.rooms()) {
            result.push_back(&room);
        }
    }
    return result;
}

std::vector<Door*> Building::all_doors() {
    std::vector<Door*> result;
    result.reserve(door_count());
    for (const auto& [level, floor] : floors_) {
        for (auto& door : floor.doors()) {
            result.push_back(&door);
        }
    }
    return result;
}

std::vector<const Door*> Building::all_doors() const {
    std::vector<const Door*> result;
    result.reserve(door_count());
    for (const auto& [level, floor] : floors_) {
        for (const auto& door : floor.doors()) {
            result.push_back(&door);
        }
    }
    return result;
}

std::vector<Stairwell*> Building::all_stairwells() {
    std::vector<Stairwell*> result;
    result.reserve(stairwell_count());
    for (auto* sw : stairwell_ptr_map_) {
        result.push_back(sw.second);
    }
    return result;
}

std::vector<const Stairwell*> Building::all_stairwells() const {
    std::vector<const Stairwell*> result;
    result.reserve(stairwell_count());
    for (const auto& [id, sw] : stairwell_ptr_map_) {
        result.push_back(sw);
    }
    return result;
}

// =============================================================================
// Egress graph
// =============================================================================

std::unordered_map<RoomId, std::vector<RoomId>> Building::egress_graph() const {
    std::unordered_map<RoomId, std::vector<RoomId>> graph;

    // Build graph from door connections
    for (const auto& [level, floor] : floors_) {
        for (const auto& door : floor.doors()) {
            if (door.room_a != INVALID_ROOM_ID && door.room_b != INVALID_ROOM_ID) {
                // Add bidirectional edge
                graph[door.room_a].push_back(door.room_b);
                graph[door.room_b].push_back(door.room_a);
            } else if (door.is_exit && door.room_a != INVALID_ROOM_ID) {
                // Exit door - connect room to "exit" node
                // We represent exits as negative room IDs
                RoomId exit_node = static_cast<RoomId>(-(int32_t)door.id);
                graph[door.room_a].push_back(exit_node);
            }
        }
    }

    return graph;
}

bool Building::are_rooms_connected(RoomId a, RoomId b) const {
    auto graph = egress_graph();

    // BFS from a to b
    std::unordered_set<RoomId> visited;
    std::queue<RoomId> queue;

    queue.push(a);
    visited.insert(a);

    while (!queue.empty()) {
        RoomId current = queue.front();
        queue.pop();

        if (current == b) {
            return true;
        }

        auto it = graph.find(current);
        if (it != graph.end()) {
            for (RoomId neighbor : it->second) {
                if (visited.find(neighbor) == visited.end()) {
                    visited.insert(neighbor);
                    queue.push(neighbor);
                }
            }
        }
    }

    return false;
}

std::vector<RoomId> Building::path_to_exit(RoomId start) const {
    auto graph = egress_graph();

    // BFS from start to any exit
    std::unordered_map<RoomId, RoomId> parent;
    std::unordered_set<RoomId> visited;
    std::queue<RoomId> queue;

    queue.push(start);
    visited.insert(start);
    parent[start] = INVALID_ROOM_ID;

    RoomId exit_found = INVALID_ROOM_ID;

    while (!queue.empty() && exit_found == INVALID_ROOM_ID) {
        RoomId current = queue.front();
        queue.pop();

        auto it = graph.find(current);
        if (it != graph.end()) {
            for (RoomId neighbor : it->second) {
                // Check if neighbor is an exit (negative ID)
                if (neighbor < static_cast<RoomId>(0x80000000) && neighbor != current) {
                    // This is an exit node
                    exit_found = neighbor;
                    parent[neighbor] = current;
                    break;
                }

                if (visited.find(neighbor) == visited.end()) {
                    visited.insert(neighbor);
                    parent[neighbor] = current;
                    queue.push(neighbor);
                }
            }
        }
    }

    // Reconstruct path
    std::vector<RoomId> path;
    if (exit_found != INVALID_ROOM_ID || !exit_door_ids_.empty()) {
        RoomId current = exit_found != INVALID_ROOM_ID ? exit_found :
                         (exit_door_ids_.empty() ? INVALID_ROOM_ID :
                          static_cast<RoomId>(-(int32_t)exit_door_ids_[0]));

        while (current != INVALID_ROOM_ID && parent.find(current) != parent.end()) {
            // Skip exit nodes (negative IDs)
            if (current >= static_cast<RoomId>(0x80000000)) {
                path.push_back(current);
            }
            current = parent[current];
        }
        std::reverse(path.begin(), path.end());
    }

    return path;
}

// =============================================================================
// Reachability verification (FMEA-06)
// =============================================================================

bool Building::is_connected() const {
    auto graph = egress_graph();
    if (graph.empty()) return true;

    // Get all rooms
    std::unordered_set<RoomId> all_rooms_set;
    for (const auto& [room_id, neighbors] : graph) {
        all_rooms_set.insert(room_id);
        for (RoomId n : neighbors) {
            all_rooms_set.insert(n);
        }
    }

    if (all_rooms_set.empty()) return true;

    // BFS from first room
    std::unordered_set<RoomId> visited;
    std::queue<RoomId> queue;

    auto first = *all_rooms_set.begin();
    queue.push(first);
    visited.insert(first);

    while (!queue.empty()) {
        RoomId current = queue.front();
        queue.pop();

        auto it = graph.find(current);
        if (it != graph.end()) {
            for (RoomId neighbor : it->second) {
                if (visited.find(neighbor) == visited.end()) {
                    visited.insert(neighbor);
                    queue.push(neighbor);
                }
            }
        }
    }

    // All rooms should be visited
    return visited.size() == all_rooms_set.size();
}

bool Building::all_rooms_can_exit() const {
    auto all_rooms_list = all_rooms();

    for (const Room* r : all_rooms_list) {
        if (r) {
            auto path = path_to_exit(r->id);
            if (path.empty()) {
                return false;
            }
        }
    }

    return !all_rooms_list.empty();
}

std::vector<RoomId> Building::unreachable_rooms() const {
    std::vector<RoomId> unreachable;
    auto all_rooms_list = all_rooms();

    for (const Room* r : all_rooms_list) {
        if (r) {
            auto path = path_to_exit(r->id);
            if (path.empty()) {
                unreachable.push_back(r->id);
            }
        }
    }

    return unreachable;
}

Building::ReachabilityReport Building::reachability_report() const {
    ReachabilityReport report;

    // Check connectivity
    report.all_connected = is_connected();
    if (!report.all_connected) {
        report.disconnected_rooms = unreachable_rooms();
        std::ostringstream oss;
        oss << "Found " << report.disconnected_rooms.size()
            << " disconnected rooms";
        report.message = oss.str();
    }

    // Check exit reachability
    report.all_can_exit = all_rooms_can_exit();
    if (!report.all_can_exit) {
        report.cannot_exit_rooms = unreachable_rooms();
        if (!report.message.empty()) report.message += "; ";
        report.message += "Found " + std::to_string(report.cannot_exit_rooms.size()) +
                         " rooms that cannot reach any exit";
    }

    return report;
}

// =============================================================================
// Validation
// =============================================================================

bool Building::is_valid() const {
    // Must have at least one floor
    if (floors_.empty()) return false;

    // All floors must be valid
    for (const auto& [level, floor] : floors_) {
        if (!floor.is_valid()) return false;
    }

    // Must have at least one exit
    if (exit_door_ids_.empty()) return false;

    // All rooms must be able to exit
    if (!all_rooms_can_exit()) return false;

    return true;
}

Building::ValidationResult Building::validate() const {
    ValidationResult result;

    // Check floors
    if (floors_.empty()) {
        result.valid = false;
        result.errors.push_back("Building has no floors");
    }

    for (const auto& [level, floor] : floors_) {
        if (!floor.is_valid()) {
            result.valid = false;
            result.errors.push_back("Floor " + std::to_string(level) +
                                    " is invalid");
        }
    }

    // Check exits
    if (exit_door_ids_.empty()) {
        result.valid = false;
        result.errors.push_back("Building has no exit doors");
    }

    // Check reachability
    auto reach_report = reachability_report();
    if (!reach_report.all_can_exit) {
        result.valid = false;
        for (RoomId id : reach_report.cannot_exit_rooms) {
            result.errors.push_back("Room " + std::to_string(id) +
                                    " cannot reach any exit");
        }
    }

    if (!reach_report.all_connected) {
        result.warnings.push_back("Building is not fully connected");
    }

    return result;
}

// =============================================================================
// Internal helpers
// =============================================================================

void Building::rebuild_room_maps() {
    room_location_.clear();
    room_ptr_map_.clear();

    for (auto& [level, floor] : floors_) {
        for (auto& room : floor.rooms()) {
            if (room.id != INVALID_ROOM_ID) {
                room_location_[room.id] = {level, room.id};
                room_ptr_map_[room.id] = &room;
            }
        }
    }
}

void Building::rebuild_door_maps() {
    door_location_.clear();
    door_ptr_map_.clear();

    for (auto& [level, floor] : floors_) {
        for (auto& door : floor.doors()) {
            if (door.id != INVALID_DOOR_ID) {
                door_location_[door.id] = {level, door.id};
                door_ptr_map_[door.id] = &door;
            }
        }
    }
}

void Building::rebuild_stairwell_maps() {
    stairwell_ptr_map_.clear();

    for (auto& [level, floor] : floors_) {
        for (auto& stairwell : floor.stairwells()) {
            if (stairwell.id != INVALID_STAIRWELL_ID) {
                stairwell_ptr_map_[stairwell.id] = &stairwell;
            }
        }
    }
}

}  // namespace evacsim
