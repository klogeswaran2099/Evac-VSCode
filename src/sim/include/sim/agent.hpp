// =============================================================================
// EVAC-SIM: Agent Model
// =============================================================================
//
// Minimal stub for Phase 1 compilation.
// Full agent-based model in Phase 3 (SPEC.md §11.3).
//
// =============================================================================

#pragma once

#include "core/types.hpp"
#include <cstdint>

namespace evacsim {

// =============================================================================
// Agent State
// =============================================================================

enum class AgentState : uint32_t {
    INACTIVE = 0,
    PREMOVEMENT = 1,
    MOVING = 2,
    EVACUATED = 3,
    BLOCKED = 4
};

// =============================================================================
// Agent
// =============================================================================

class Agent {
public:
    Agent();
    Agent(uint32_t id, uint64_t seed);
    
    uint32_t id() const { return id_; }
    uint64_t seed() const { return seed_; }
    
    Vec2 position() const { return position_; }
    void set_position(const Vec2& pos) { position_ = pos; }
    
    float speed() const { return speed_; }
    void set_speed(float s) { speed_ = s; }
    
    AgentState state() const { return state_; }
    void set_state(AgentState s) { state_ = s; }
    
private:
    uint32_t id_ = 0;
    uint64_t seed_ = 0;
    Vec2 position_{0.0f, 0.0f};
    float speed_ = 1.2f;
    AgentState state_ = AgentState::INACTIVE;
};

} // namespace evacsim
