// =============================================================================
// EVAC-SIM: Reachability Analysis
// =============================================================================
//
// This file provides reachability analysis for the building model.
// It verifies that all rooms can reach at least one exit.
//
// FMEA-06: Disconnected egress graph
//   Severity: 10 | Detectability: 3 | Occurrence: 4 | RPN: 120
//
// =============================================================================

#pragma once

#include <building/building.hpp>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <queue>

namespace evacsim {

// =============================================================================
// Reachability Result
// =============================================================================

struct ReachabilityResult {
    bool all_reachable = true;
    std::vector<RoomId> unreachable_rooms;
    std::unordered_map<RoomId, std::vector<RoomId>> exit_paths;  // room -> path to exit

    // Statistics
    size_t total_rooms = 0;
    size_t reachable_rooms = 0;
    float32 average_path_length = 0.0f;
};

// =============================================================================
// Reachability Analyzer
// =============================================================================

class ReachabilityAnalyzer {
public:
    explicit ReachabilityAnalyzer(const Building& building);

    // Full reachability analysis
    ReachabilityResult analyze();

    // Check if single room can reach exit
    bool can_reach_exit(RoomId room) const;

    // Get path from room to nearest exit
    std::vector<RoomId> path_to_exit(RoomId room) const;

    // Get all rooms that can reach a specific exit
    std::vector<RoomId> rooms_reaching_exit(DoorId exit_door) const;

    // Check if building has any valid exits
    bool has_valid_exits() const { return !exit_doors_.empty(); }

    // Get exit doors
    const std::vector<DoorId>& exit_doors() const { return exit_doors_; }

private:
    const Building& building_;

    // Cached egress graph
    std::unordered_map<RoomId, std::vector<RoomId>> egress_graph_;

    // Exit door IDs
    std::vector<DoorId> exit_doors_;

    // Build egress graph from building
    void build_egress_graph();

    // BFS from room to find nearest exit
    std::vector<RoomId> bfs_to_exit(RoomId start) const;
};

// =============================================================================
// Inline Implementations
// =============================================================================

inline ReachabilityAnalyzer::ReachabilityAnalyzer(const Building& building)
    : building_(building) {
    build_egress_graph();
}

inline bool ReachabilityAnalyzer::can_reach_exit(RoomId room) const {
    return !bfs_to_exit(room).empty();
}

inline std::vector<RoomId> ReachabilityAnalyzer::path_to_exit(RoomId room) const {
    return bfs_to_exit(room);
}

}  // namespace evacsim
