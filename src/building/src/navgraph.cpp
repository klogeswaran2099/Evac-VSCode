// =============================================================================
// EVAC-SIM: Navigation Graph Implementation
// =============================================================================

#include <building/navgraph.hpp>
#include <algorithm>
#include <cmath>
#include <queue>
#include <limits>

namespace evacsim {

// =============================================================================
// Construction
// =============================================================================

NavGraph::NavGraph(const Building& building) {
    next_node_id_ = 0;

    // Add room centroid nodes
    for (auto* room : building.all_rooms()) {
        if (!room) continue;

        NavNode node;
        node.id = next_node_id_++;
        node.type = NavNodeType::ROOM_CENTROID;
        node.position = room->geometry.centroid();
        node.room_id = room->id;

        // Find floor level for this room
        for (const auto& [level, floor] : building.floors()) {
            for (const auto& r : floor.rooms()) {
                if (r.id == room->id) {
                    node.level = level;
                    break;
                }
            }
        }

        add_node(node);
        room_to_node_[room->id] = node.id;
    }

    // Add door nodes and edges
    for (auto* door : building.all_doors()) {
        if (!door) continue;

        // Create node at door center
        NavNode node;
        node.id = next_node_id_++;
        node.type = door->is_exit ? NavNodeType::EXIT_POINT : NavNodeType::DOOR_CENTER;
        node.position = (door->line.a.pos + door->line.b.pos) * 0.5f;
        node.level = door->level;
        node.door_id = door->id;

        add_node(node);
        door_to_node_[door->id] = node.id;

        if (door->is_exit) {
            exit_nodes_.push_back(node.id);
        }

        // Connect door to adjacent rooms
        if (door->room_a != INVALID_ROOM_ID) {
            auto room_a_it = room_to_node_.find(door->room_a);
            if (room_a_it != room_to_node_.end()) {
                NavEdge edge;
                edge.from_id = room_a_it->second;
                edge.to_id = node.id;
                edge.door_id = door->id;
                edge.distance = (node.position - nodes_[edge.from_id].position).length();
                add_edge(edge);

                // Reverse edge
                edge.from_id = node.id;
                edge.to_id = room_a_it->second;
                edge.distance = (node.position - nodes_[edge.to_id].position).length();
                add_edge(edge);
            }
        }

        if (door->room_b != INVALID_ROOM_ID) {
            auto room_b_it = room_to_node_.find(door->room_b);
            if (room_b_it != room_to_node_.end()) {
                NavEdge edge;
                edge.from_id = room_b_it->second;
                edge.to_id = node.id;
                edge.door_id = door->id;
                edge.distance = (node.position - nodes_[edge.from_id].position).length();
                add_edge(edge);

                // Reverse edge
                edge.from_id = node.id;
                edge.to_id = room_b_it->second;
                edge.distance = (node.position - nodes_[edge.to_id].position).length();
                add_edge(edge);
            }
        }
    }

    // Add stair connections
    for (auto* stairwell : building.all_stairwells()) {
        if (!stairwell) continue;

        // Sort levels
        std::vector<uint32> levels = stairwell->levels;
        std::sort(levels.begin(), levels.end());

        // Connect consecutive levels
        for (size_t i = 0; i + 1 < levels.size(); ++i) {
            uint32 lower_level = levels[i];
            uint32 upper_level = levels[i + 1];

            // Find doors on these levels that belong to this stairwell
            const Floor* lower_floor = building.floor(lower_level);
            const Floor* upper_floor = building.floor(upper_level);

            if (!lower_floor || !upper_floor) continue;

            // Find stair doors
            DoorId lower_door_id = INVALID_DOOR_ID;
            DoorId upper_door_id = INVALID_DOOR_ID;

            for (const auto& door : lower_floor->doors()) {
                if (door.stairwell_id == stairwell->id) {
                    lower_door_id = door.id;
                    break;
                }
            }

            for (const auto& door : upper_floor->doors()) {
                if (door.stairwell_id == stairwell->id) {
                    upper_door_id = door.id;
                    break;
                }
            }

            if (lower_door_id != INVALID_DOOR_ID && upper_door_id != INVALID_DOOR_ID) {
                auto lower_it = door_to_node_.find(lower_door_id);
                auto upper_it = door_to_node_.find(upper_door_id);

                if (lower_it != door_to_node_.end() && upper_it != door_to_node_.end()) {
                    uint64_t lower_node = lower_it->second;
                    uint64_t upper_node = upper_it->second;

                    // Calculate stair distance (horizontal + vertical)
                    const NavNode& lower_n = nodes_[lower_node];
                    const NavNode& upper_n = nodes_[upper_node];
                    float32 horizontal = (upper_n.position - lower_n.position).length();
                    float32 vertical = stairwell->height() * (upper_level - lower_level);
                    float32 stair_dist = std::sqrt(horizontal * horizontal + vertical * vertical);

                    // Stair down edge
                    NavEdge down_edge;
                    down_edge.from_id = upper_node;
                    down_edge.to_id = lower_node;
                    down_edge.distance = stair_dist;
                    down_edge.type = NavEdge::Type::STAIR_DOWN;
                    down_edge.stairwell_id = stairwell->id;
                    add_edge(down_edge);

                    // Stair up edge
                    NavEdge up_edge;
                    up_edge.from_id = lower_node;
                    up_edge.to_id = upper_node;
                    up_edge.distance = stair_dist;
                    up_edge.type = NavEdge::Type::STAIR_UP;
                    up_edge.stairwell_id = stairwell->id;
                    add_edge(up_edge);
                }
            }
        }
    }
}

// =============================================================================
// Node and Edge Access
// =============================================================================

NavNode* NavGraph::node(uint64_t id) {
    auto it = nodes_.find(id);
    return it != nodes_.end() ? &it->second : nullptr;
}

const NavNode* NavGraph::node(uint64_t id) const {
    auto it = nodes_.find(id);
    return it != nodes_.end() ? &it->second : nullptr;
}

const std::vector<NavEdge>& NavGraph::edges_from(uint64_t node_id) const {
    static const std::vector<NavEdge> empty;
    auto it = edges_.find(node_id);
    return it != edges_.end() ? it->second : empty;
}

std::vector<NavEdge>& NavGraph::edges_from(uint64_t node_id) {
    static std::vector<NavEdge> empty;
    auto it = edges_.find(node_id);
    return it != edges_.end() ? it->second : empty;
}

// =============================================================================
// Internal Helpers
// =============================================================================

void NavGraph::add_node(const NavNode& node) {
    nodes_[node.id] = node;
}

void NavGraph::add_edge(const NavEdge& edge) {
    edges_[edge.from_id].push_back(edge);
    edge_count_++;
}

// =============================================================================
// Path Finding
// =============================================================================

std::vector<uint64_t> NavGraph::dijkstra(uint64_t from, uint64_t to) const {
    // Priority queue: (distance, node_id)
    using PQItem = std::pair<float32, uint64_t>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> pq;

    // Distance map
    std::unordered_map<uint64_t, float32> dist;
    std::unordered_map<uint64_t, uint64_t> parent;

    // Initialize
    dist[from] = 0.0f;
    pq.push({0.0f, from});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        // Found destination
        if (u == to) {
            break;
        }

        // Skip if we've found a better path
        if (d > dist[u]) {
            continue;
        }

        // Relax edges
        auto it = edges_.find(u);
        if (it == edges_.end()) continue;

        for (const NavEdge& edge : it->second) {
            float32 new_dist = dist[u] + edge.distance;
            auto v_it = dist.find(edge.to_id);

            if (v_it == dist.end() || new_dist < v_it->second) {
                dist[edge.to_id] = new_dist;
                parent[edge.to_id] = u;
                pq.push({new_dist, edge.to_id});
            }
        }
    }

    // Reconstruct path
    std::vector<uint64_t> path;
    if (dist.find(to) == dist.end()) {
        return path;  // No path found
    }

    uint64_t current = to;
    while (current != from) {
        path.push_back(current);
        auto it = parent.find(current);
        if (it == parent.end()) {
            return {};  // Path broken
        }
        current = it->second;
    }
    path.push_back(from);
    std::reverse(path.begin(), path.end());

    return path;
}

std::vector<uint64_t> NavGraph::shortest_path(uint64_t from, uint64_t to) const {
    return dijkstra(from, to);
}

float32 NavGraph::path_distance(uint64_t from, uint64_t to) const {
    auto path = shortest_path(from, to);
    if (path.empty()) {
        return std::numeric_limits<float32>::infinity();
    }

    float32 total = 0.0f;
    for (size_t i = 0; i + 1 < path.size(); ++i) {
        const auto& edges = edges_.at(path[i]);
        for (const NavEdge& edge : edges) {
            if (edge.to_id == path[i + 1]) {
                total += edge.distance;
                break;
            }
        }
    }
    return total;
}

std::vector<NavNode> NavGraph::path_nodes(uint64_t from, uint64_t to) const {
    auto path_ids = shortest_path(from, to);
    std::vector<NavNode> result;
    result.reserve(path_ids.size());

    for (uint64_t id : path_ids) {
        auto it = nodes_.find(id);
        if (it != nodes_.end()) {
            result.push_back(it->second);
        }
    }
    return result;
}

// =============================================================================
// Room Connectivity
// =============================================================================

std::vector<RoomId> NavGraph::connected_rooms(RoomId room) const {
    std::vector<RoomId> connected;

    auto it = room_to_node_.find(room);
    if (it == room_to_node_.end()) {
        return connected;
    }

    uint64_t room_node = it->second;

    // BFS
    std::unordered_set<uint64_t> visited;
    std::queue<uint64_t> queue;
    queue.push(room_node);
    visited.insert(room_node);

    while (!queue.empty()) {
        uint64_t current = queue.front();
        queue.pop();

        // Find room for this node
        const NavNode& node = nodes_.at(current);
        if (node.room_id != INVALID_ROOM_ID && node.room_id != room) {
            connected.push_back(node.room_id);
        }

        // Explore edges
        auto edges_it = edges_.find(current);
        if (edges_it != edges_.end()) {
            for (const NavEdge& edge : edges_it->second) {
                if (visited.find(edge.to_id) == visited.end()) {
                    visited.insert(edge.to_id);
                    queue.push(edge.to_id);
                }
            }
        }
    }

    return connected;
}

// =============================================================================
// Validation
// =============================================================================

bool NavGraph::is_valid() const {
    // Must have nodes
    if (nodes_.empty()) return false;

    // All nodes must have positions
    for (const auto& [id, node] : nodes_) {
        (void)id;
        if (node.position.length_squared() < 0) {
            return false;  // Invalid position
        }
    }

    // All edges must reference valid nodes
    for (const auto& [from, edges] : edges_) {
        if (nodes_.find(from) == nodes_.end()) {
            return false;
        }
        for (const NavEdge& edge : edges) {
            if (nodes_.find(edge.to_id) == nodes_.end()) {
                return false;
            }
        }
    }

    return true;
}

bool NavGraph::is_connected() const {
    if (nodes_.empty()) return true;

    // BFS from first node
    std::unordered_set<uint64_t> visited;
    std::queue<uint64_t> queue;

    auto first = nodes_.begin()->first;
    queue.push(first);
    visited.insert(first);

    while (!queue.empty()) {
        uint64_t current = queue.front();
        queue.pop();

        auto it = edges_.find(current);
        if (it != edges_.end()) {
            for (const NavEdge& edge : it->second) {
                if (visited.find(edge.to_id) == visited.end()) {
                    visited.insert(edge.to_id);
                    queue.push(edge.to_id);
                }
            }
        }
    }

    return visited.size() == nodes_.size();
}

}  // namespace evacsim
