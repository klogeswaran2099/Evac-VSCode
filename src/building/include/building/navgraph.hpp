// =============================================================================
// EVAC-SIM: Navigation Graph Module Header
// =============================================================================

#pragma once

#include "core/types.hpp"
#include <unordered_map>
#include <vector>
#include <optional>
#include <queue>
#include <limits>
#include <algorithm>

namespace evacsim {

// =============================================================================
// NavEdge
// =============================================================================

struct NavEdge {
    uint32_t target = 0;
    float weight = 0.0f;
};

// =============================================================================
// NavGraph
// =============================================================================

class NavGraph {
public:
    NavGraph();
    ~NavGraph();
    
    void add_node(uint32_t id, const Vec2& position);
    void add_edge(uint32_t from, uint32_t to, float weight);
    
    bool has_node(uint32_t id) const;
    std::optional<Vec2> get_node_position(uint32_t id) const;
    const std::unordered_map<uint32_t, Vec2>& all_nodes() const;
    const std::vector<NavEdge>& edges_from(uint32_t node_id) const;
    
    std::optional<std::vector<uint32_t>> shortest_path(uint32_t from, uint32_t to) const;
    std::optional<float> shortest_distance(uint32_t from, uint32_t to) const;
    std::optional<std::pair<uint32_t, float>> nearest_exit_node(const Vec2& position) const;
    std::optional<float> distance_to_nearest_exit(const Vec2& position) const;
    
private:
    std::unordered_map<uint32_t, Vec2> nodes_;
    std::unordered_map<uint32_t, std::vector<NavEdge>> edges_;
};

} // namespace evacsim
