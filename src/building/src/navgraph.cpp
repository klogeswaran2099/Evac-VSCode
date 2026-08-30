// =============================================================================
// EVAC-SIM: Navigation Graph Module
// =============================================================================

#include "building/navgraph.hpp"

namespace evacsim {

// =============================================================================
// NavGraph implementation
// =============================================================================

NavGraph::NavGraph() = default;
NavGraph::~NavGraph() = default;

void NavGraph::add_node(uint32_t id, const Vec2& position) {
    nodes_[id] = position;
}

void NavGraph::add_edge(uint32_t from, uint32_t to, float weight) {
    edges_[from].push_back({to, weight});
}

bool NavGraph::has_node(uint32_t id) const {
    return nodes_.find(id) != nodes_.end();
}

std::optional<Vec2> NavGraph::get_node_position(uint32_t id) const {
    auto it = nodes_.find(id);
    if (it != nodes_.end()) return it->second;
    return std::nullopt;
}

const std::unordered_map<uint32_t, Vec2>& NavGraph::all_nodes() const {
    return nodes_;
}

const std::vector<NavEdge>& NavGraph::edges_from(uint32_t node_id) const {
    static const std::vector<NavEdge> empty;
    auto it = edges_.find(node_id);
    if (it != edges_.end()) return it->second;
    return empty;
}

std::optional<std::vector<uint32_t>> NavGraph::shortest_path(uint32_t from, uint32_t to) const {
    if (!has_node(from) || !has_node(to)) return std::nullopt;
    if (from == to) return std::vector<uint32_t>{from};
    
    std::unordered_map<uint32_t, uint32_t> came_from;
    std::queue<uint32_t> q;
    
    q.push(from);
    came_from[from] = from;
    
    while (!q.empty()) {
        uint32_t current = q.front();
        q.pop();
        
        if (current == to) {
            std::vector<uint32_t> path;
            uint32_t node = to;
            while (node != from) {
                path.push_back(node);
                node = came_from[node];
            }
            path.push_back(from);
            std::reverse(path.begin(), path.end());
            return path;
        }
        
        for (const auto& edge : edges_from(current)) {
            if (came_from.find(edge.target) == came_from.end()) {
                came_from[edge.target] = current;
                q.push(edge.target);
            }
        }
    }
    
    return std::nullopt;
}

std::optional<float> NavGraph::shortest_distance(uint32_t from, uint32_t to) const {
    auto path = shortest_path(from, to);
    if (!path) return std::nullopt;
    
    float dist = 0.0f;
    for (size_t i = 0; i < path->size() - 1; ++i) {
        for (const auto& edge : edges_from((*path)[i])) {
            if (edge.target == (*path)[i + 1]) {
                dist += edge.weight;
                break;
            }
        }
    }
    return dist;
}

std::optional<std::pair<uint32_t, float>> NavGraph::nearest_exit_node(const Vec2& position) const {
    if (nodes_.empty()) return std::nullopt;
    
    uint32_t best_node = 0;
    float best_dist = std::numeric_limits<float>::max();
    
    for (const auto& [id, pos] : nodes_) {
        Vec2 diff = pos - position;
        float dist = diff.length();
        if (dist < best_dist) {
            best_dist = dist;
            best_node = id;
        }
    }
    
    return std::make_pair(best_node, best_dist);
}

std::optional<float> NavGraph::distance_to_nearest_exit(const Vec2& position) const {
    auto result = nearest_exit_node(position);
    if (result) return result->second;
    return std::nullopt;
}

} // namespace evacsim
