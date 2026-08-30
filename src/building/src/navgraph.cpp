// =============================================================================
// EVAC-SIM: Navigation Graph Implementation (Simplified for Phase 1)
// =============================================================================

#include <building/navgraph.hpp>
#include <algorithm>
#include <cmath>
#include <queue>
#include <limits>

namespace evacsim {

// =============================================================================
// Construction (simplified for Phase 1)
// =============================================================================

NavGraph::NavGraph(const Building& building) {
    next_node_id_ = 0;
    // Simplified: create nodes but don't build full graph yet
    (void)building;  // Suppress unused parameter warning
}

// =============================================================================
// Node access
// =============================================================================

NavNode* NavGraph::node(uint64_t id) {
    auto it = nodes_.find(id);
    return (it != nodes_.end()) ? &it->second : nullptr;
}

const NavNode* NavGraph::node(uint64_t id) const {
    auto it = nodes_.find(id);
    return (it != nodes_.end()) ? &it->second : nullptr;
}

// =============================================================================
// Edge access
// =============================================================================

const std::vector<NavEdge>& NavGraph::edges_from(uint64_t node_id) const {
    static const std::vector<NavEdge> empty;
    auto it = edges_.find(node_id);
    return (it != edges_.end()) ? it->second : empty;
}

std::vector<NavEdge>& NavGraph::edges_from(uint64_t node_id) {
    return edges_[node_id];
}

// =============================================================================
// Dijkstra shortest path (simplified)
// =============================================================================

std::vector<uint64_t> NavGraph::shortest_path(uint64_t from, uint64_t to) const {
    if (from == to) {
        return {from};
    }
    return {};  // Simplified: empty path for Phase 1
}

float32 NavGraph::shortest_distance(uint64_t from, uint64_t to) const {
    auto path = shortest_path(from, to);
    if (path.empty()) return std::numeric_limits<float32>::infinity();
    float32 dist = 0.0f;
    for (size_t i = 0; i + 1 < path.size(); ++i) {
        const auto& edges = edges_from(path[i]);
        for (const auto& edge : edges) {
            if (edge.to_id == path[i + 1]) {
                dist += edge.distance;
                break;
            }
        }
    }
    return dist;
}

// =============================================================================
// Distance queries
// =============================================================================

float32 NavGraph::distance_to_nearest_exit(const Vec2& position) const {
    return std::numeric_limits<float32>::infinity();
}

uint64_t NavGraph::nearest_exit_node(const Vec2& position) const {
    return UINT64_MAX;  // Invalid node ID
}

}  // namespace evacsim
