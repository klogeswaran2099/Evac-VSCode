// =============================================================================
// EVAC-SIM: Navigation Graph
// =============================================================================
//
// This file provides the navigation graph for the building model.
// The navigation graph represents valid paths through the building for agents.
//
// =============================================================================

#pragma once

#include <building/building.hpp>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <memory>

namespace evacsim {

// =============================================================================
// Node Types
// =============================================================================

enum class NavNodeType : uint8 {
    ROOM_CENTROID = 0,  // Node in room centroid
    DOOR_CENTER = 1,    // Node at door center
    FLOOR_LANDING = 2,  // Stair landing
    EXIT_POINT = 3       // Exit location
};

// =============================================================================
// Navigation Node
// =============================================================================

struct NavNode {
    uint64_t id = 0;
    NavNodeType type = NavNodeType::ROOM_CENTROID;
    Vec2 position;           // World position
    uint32 level = 0;        // Floor level
    RoomId room_id = INVALID_ROOM_ID;
    DoorId door_id = INVALID_DOOR_ID;
    StairwellId stairwell_id = INVALID_STAIRWELL_ID;

    // Connection to this node
    float32 cost = 0.0f;  // Cost to reach this node (distance)
};

// =============================================================================
// Navigation Edge
// =============================================================================

struct NavEdge {
    uint64_t from_id = 0;
    uint64_t to_id = 0;
    float32 distance = 0.0f;      // Euclidean distance
    float32 path_distance = 0.0f; // Along-wall path distance

    // Edge properties
    enum class Type : uint8 {
        HORIZONTAL = 0,  // Same floor
        STAIR_UP = 1,    // Stairs going up
        STAIR_DOWN = 2,  // Stairs going down
        EXIT = 3         // To exit
    };
    Type type = Type::HORIZONTAL;

    DoorId door_id = INVALID_DOOR_ID;  // Door this edge passes through
    bool is_evacuation_route = true;
};

// =============================================================================
// Navigation Graph
// =============================================================================

class NavGraph {
public:
    NavGraph() = default;

    // Build graph from building
    explicit NavGraph(const Building& building);

    // Node access
    const NavNode* node(uint64_t id) const;
    NavNode* node(uint64_t id);

    const std::unordered_map<uint64_t, NavNode>& nodes() const { return nodes_; }
    size_t node_count() const { return nodes_.size(); }

    // Edge access
    const std::vector<NavEdge>& edges_from(uint64_t node_id) const;
    std::vector<NavEdge>& edges_from(uint64_t node_id);

    const std::unordered_map<uint64_t, std::vector<NavEdge>>& edges() const { return edges_; }
    size_t edge_count() const { return edge_count_; }

    // Graph queries
    std::vector<uint64_t> shortest_path(uint64_t from, uint64_t to) const;
    float32 path_distance(uint64_t from, uint64_t to) const;

    // Path through building
    std::vector<NavNode> path_nodes(uint64_t from, uint64_t to) const;

    // Room connectivity
    std::vector<RoomId> connected_rooms(RoomId room) const;

    // Exits
    const std::vector<uint64_t>& exit_nodes() const { return exit_nodes_; }
    size_t exit_count() const { return exit_nodes_.size(); }

    // Validation
    bool is_valid() const;
    bool is_connected() const;

private:
    std::unordered_map<uint64_t, NavNode> nodes_;
    std::unordered_map<uint64_t, std::vector<NavEdge>> edges_;
    std::unordered_map<RoomId, uint64_t> room_to_node_;
    std::unordered_map<DoorId, uint64_t> door_to_node_;
    std::vector<uint64_t> exit_nodes_;
    size_t edge_count_ = 0;

    uint64_t next_node_id_ = 0;

    void add_node(const NavNode& node);
    void add_edge(const NavEdge& edge);

    // Dijkstra's algorithm for shortest path
    std::vector<uint64_t> dijkstra(uint64_t from, uint64_t to) const;
};

}  // namespace evacsim
