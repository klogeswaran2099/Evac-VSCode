// =============================================================================
// EVAC-SIM: Agent Model
// =============================================================================
//
// This file provides the Agent class for evacuation simulation.
// Each agent represents a single person in the simulation.
//
// Agent State Machine:
//   AWARE → EVACUATING → EXITED
//           ↓
//         STUCK (if unable to move)
//
// =============================================================================

#pragma once

#include <evac-sim/types.hpp>
#include <sim/spatial_index.hpp>
#include <string>
#include <cstdint>

namespace evacsim {

// =============================================================================
// Agent State
// =============================================================================

enum class AgentState : uint8 {
    AWARE = 0,         // Aware of emergency, not yet moving
    EVACUATING = 1,    // Moving toward exit
    EXITED = 2,        // Successfully exited building
    STUCK = 3          // Unable to move (congestion)
};

// =============================================================================
// Agent
// =============================================================================

struct Agent {
    // Identity
    AgentId id = INVALID_AGENT_ID;
    OccupantClass occupant_class = OccupantClass::ADULT;

    // State
    AgentState state = AgentState::AWARE;

    // Position and movement
    Vec2 position{0.0f, 0.0f};      // Current position (meters)
    Vec2 velocity{0.0f, 0.0f};      // Current velocity (m/s)
    Vec2 preferred_velocity{0.0f, 0.0f};  // Desired velocity before constraints

    // Room assignment
    RoomId current_room = INVALID_ROOM_ID;
    DoorId nearest_exit_door = INVALID_DOOR_ID;

    // Timing (RSET components)
    Time t_detected = 0.0f;   // Time when agent detected emergency
    Time t_aware = 0.0f;      // Time when agent became aware
    Time t_evac_start = 0.0f; // Time when agent started evacuating
    Time t_exited = INVALID_TIME;  // Time when agent exited

    // Movement parameters (from profiles.toml)
    float32 walking_speed = 1.2f;  // m/s [P1] - Weidmann adults
    float32 reaction_time = 60.0f; // seconds [P2] - Office scenario

    // Demographics (for ORCA steering)
    float32 radius = 0.3f;  // meters [P3] - Collision radius
    float32 max_speed = 2.0f;  // m/s [P1] - Max walking speed

    // Position in building
    uint32 floor_level = 0;  // Current floor level

    // =======================================================================
    // State queries
    // =======================================================================

    bool is_aware() const { return state != AgentState::AWARE; }
    bool is_evacuating() const { return state == AgentState::EVACUATING; }
    bool has_exited() const { return state == AgentState::EXITED; }
    bool is_stuck() const { return state == AgentState::STUCK; }

    // =======================================================================
    // Timing
    // =======================================================================

    // Pre-movement time (t_aware to t_evac_start)
    Time premovement_time() const {
        if (t_evac_start <= 0.0f || t_aware <= 0.0f) return 0.0f;
        return t_evac_start - t_aware;
    }

    // Total RSET for this agent
    Time RSET() const {
        if (t_exited <= 0.0f || t_detected <= 0.0f) return 0.0f;
        return t_exited - t_detected;
    }

    // =======================================================================
    // Movement
    // =======================================================================

    // Speed (magnitude of velocity)
    float32 speed() const { return velocity.length(); }

    // Update position based on velocity and timestep
    void integrate_position(float32 dt) {
        position += velocity * dt;
    }

    // Set velocity to preferred direction with given speed
    void set_preferred_direction(const Vec2& direction, float32 speed) {
        Vec2 dir = direction.normalized();
        preferred_velocity = dir * std::min(speed, max_speed);
    }

    // =======================================================================
    // Occupant class properties
    // =======================================================================

    // Get walking speed for this occupant class
    // Source: SFPE Handbook 5th Ed. [P1]
    static float32 default_walking_speed(OccupantClass oc);

    // Get radius for this occupant class
    // Source: Engineering judgment [P3]
    static float32 default_radius(OccupantClass oc);

    // Get reaction time for this occupant class
    // Source: profiles.toml [P2]
    static float32 default_reaction_time(OccupantClass oc);
};

// =============================================================================
// Agent Factory
// =============================================================================

class AgentFactory {
public:
    AgentFactory() = default;

    // Create an agent with default values
    Agent* create_agent(AgentId id);

    // Create an agent with specific occupant class
    Agent* create_agent(AgentId id, OccupantClass occupant_class);

    // Create an agent at a specific position
    Agent* create_agent_at(AgentId id, const Vec2& position);

    // Create multiple agents in a room
    std::vector<Agent*> create_agents_in_room(
        uint32 count,
        RoomId room_id,
        const geometry::Polygon& room_geometry
    );

    // Get all created agents
    const std::vector<Agent*>& agents() const { return agents_; }

    // Get agent by ID
    Agent* get_agent(AgentId id);
    const Agent* get_agent(AgentId id) const;

    // Clear all agents
    void clear();

private:
    std::vector<Agent> agent_storage_;
    std::vector<Agent*> agents_;
    std::unordered_map<AgentId, size_t> agent_index_;
};

// =============================================================================
// Inline implementations
// =============================================================================

inline float32 Agent::default_walking_speed(OccupantClass oc) {
    switch (oc) {
        case OccupantClass::ADULT: return 1.2f;    // [P1] SFPE
        case OccupantClass::CHILD: return 0.9f;    // [P2] Estimated
        case OccupantClass::ELDERLY: return 0.8f;  // [P2] Estimated
        case OccupantClass::WHEELCHAIR: return 0.6f; // [P2] Estimated
        case OccupantClass::FAMILIAR: return 1.4f; // [P2] Estimated
        default: return 1.2f;
    }
}

inline float32 Agent::default_radius(OccupantClass oc) {
    switch (oc) {
        case OccupantClass::ADULT: return 0.3f;     // [P3]
        case OccupantClass::CHILD: return 0.25f;   // [P3]
        case OccupantClass::ELDERLY: return 0.3f;  // [P3]
        case OccupantClass::WHEELCHAIR: return 0.4f; // [P3]
        case OccupantClass::FAMILIAR: return 0.3f; // [P3]
        default: return 0.3f;
    }
}

inline float32 Agent::default_reaction_time(OccupantClass oc) {
    switch (oc) {
        case OccupantClass::ADULT: return 60.0f;    // [P2] Office scenario
        case OccupantClass::CHILD: return 90.0f;   // [P2] School scenario
        case OccupantClass::ELDERLY: return 120.0f; // [P2] Hospital scenario
        case OccupantClass::WHEELCHAIR: return 180.0f; // [P2] Hospital
        case OccupantClass::FAMILIAR: return 30.0f; // [P2] Estimated
        default: return 60.0f;
    }
}

// =============================================================================
// Agent Factory Implementation
// =============================================================================

inline Agent* AgentFactory::create_agent(AgentId id) {
    return create_agent(id, OccupantClass::ADULT);
}

inline Agent* AgentFactory::create_agent(AgentId id, OccupantClass occupant_class) {
    Agent agent;
    agent.id = id;
    agent.occupant_class = occupant_class;
    agent.walking_speed = Agent::default_walking_speed(occupant_class);
    agent.radius = Agent::default_radius(occupant_class);
    agent.reaction_time = Agent::default_reaction_time(occupant_class);

    agent_storage_.push_back(std::move(agent));
    Agent* ptr = &agent_storage_.back();
    agents_.push_back(ptr);
    agent_index_[id] = agents_.size() - 1;

    return ptr;
}

inline Agent* AgentFactory::create_agent_at(AgentId id, const Vec2& position) {
    Agent* agent = create_agent(id);
    agent->position = position;
    return agent;
}

inline Agent* AgentFactory::get_agent(AgentId id) {
    auto it = agent_index_.find(id);
    if (it != agent_index_.end() && it->second < agents_.size()) {
        return agents_[it->second];
    }
    return nullptr;
}

inline const Agent* AgentFactory::get_agent(AgentId id) const {
    auto it = agent_index_.find(id);
    if (it != agent_index_.end() && it->second < agents_.size()) {
        return agents_[it->second];
    }
    return nullptr;
}

inline void AgentFactory::clear() {
    agent_storage_.clear();
    agents_.clear();
    agent_index_.clear();
}

}  // namespace evacsim
