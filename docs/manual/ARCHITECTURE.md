# EVAC-SIM Architecture

**Version:** 1.0.0 | **Status:** Phase 0 Complete | **Last Updated:** 2026-08-29

---

## Overview

EVAC-SIM is a building evacuation simulator designed for performance-based life-safety analysis. It supports two simulation modes:

1. **Hydraulic Mode** - SFPE network-flow implementation for compliance calculations
2. **Steering Mode** - Agent-based ORCA simulation for realistic RSET estimation

---

## System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                      EVAC-SIM Architecture                   │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  ┌──────────────┐     ┌──────────────┐     ┌──────────────┐ │
│  │   CLI/Config │────▶│   Simulator  │────▶│   Results    │ │
│  │   (Phase 1)  │     │   (Phase 2)  │     │  (Phase 4)   │ │
│  └──────────────┘     └──────────────┘     └──────────────┘ │
│         │                    │                    │         │
│         ▼                    ▼                    ▼         │
│  ┌──────────────┐     ┌──────────────┐     ┌──────────────┐ │
│  │   Building   │────▶│    Agent     │────▶│   Logger     │ │
│  │    Model     │     │    Model     │     │  (Phase 0)   │ │
│  │  (Phase 2)   │     │  (Phase 3)   │     │              │ │
│  └──────────────┘     └──────────────┘     └──────────────┘ │
│         │                    │                    │         │
│         └────────────────────┴────────────────────┘         │
│                          │                                  │
│                          ▼                                  │
│                 ┌──────────────┐                            │
│                 │   Determinism │                           │
│                 │   Framework   │                           │
│                 │  (Phase 1)    │                           │
│                 └──────────────┘                            │
│                                                              │
└─────────────────────────────────────────────────────────────┘
```

---

## Module Structure

### Phase 0: Core Infrastructure (Complete)

```
src/core/
├── include/core/
│   ├── types.hpp      # Vec2, Timeline, OccupantClass, EventType, Result<T>
│   ├── errors.hpp     # ErrorCode, ErrorSeverity, EvacsimError, ErrorCollector
│   ├── logging.hpp    # Logger interface, spdlog integration
│   ├── config.hpp     # Configuration loading, CLI parsing
│   ├── params.hpp     # All parameter structures
│   └── philox.hpp     # Philox4x32-10 counter-based RNG
└── src/
    ├── config.cpp     # TOML loading, CLI argument parsing
    ├── errors.cpp     # Error collection and reporting
    ├── logging.cpp    # spdlog setup and configuration
    ├── params.cpp     # Parameter loading and validation
    └── philox.cpp     # Philox implementation
```

### Phase 2: Building Model (Planned)

```
src/building/
├── include/
│   ├── Building.hpp   # Building container
│   ├── Floor.hpp      # Floor level
│   ├── Room.hpp       # Room geometry
│   └── Geometry.hpp   # Point, Line, Polygon, Circle
└── src/
    ├── Building.cpp
    ├── Floor.cpp
    ├── Room.cpp
    └── Geometry.cpp
```

### Phase 2: Hydraulic Engine (Planned)

```
src/hydraulic/
├── include/
│   ├── HydraulicEngine.hpp  # SFPE flow calculations
│   ├── FlowCalculator.hpp   # Door/floor flow
│   └── JamModel.hpp         # Congestion handling
└── src/
    ├── HydraulicEngine.cpp
    ├── FlowCalculator.cpp
    └── JamModel.cpp
```

### Phase 3: Steering Engine (Planned)

```
src/sim/
├── include/
│   ├── Agent.hpp      # Agent state and behavior
│   ├── ORCA.hpp       # ORCA velocity obstacles
│   ├── Contact.hpp    # Agent-agent contact
│   └── Impatience.hpp # Behavioral impatience
└── src/
    ├── Agent.cpp
    ├── ORCA.cpp
    ├── Contact.cpp
    └── Impatience.cpp
```

---

## Design Decisions

| Decision | Rationale | Reference |
|----------|-----------|-----------|
| **Philox4x32-10 RNG** | Counter-based, GPU-friendly, passes BigCrush | SPEC.md §12 |
| **TOML parameters** | Human-readable, validated schema, standard | SPEC.md §15 |
| **Catch2 testing** | Header-only, modern C++17, BDD style | SPEC.md §13 |
| **CMake FetchContent** | No external dependencies, reproducible builds | SPEC.md §10 |
| **SI units only** | Avoid imperial confusion, standard engineering | SPEC.md §2.1 |
| **Header-only core** | Fast compile times, easy integration | Design choice |
| **Two-mode simulation** | Compliance (hydraulic) + Realism (steering) | SPEC.md §1.2 |

---

## Data Flow

### Simulation Loop

```
1. Initialize
   ├── Load building model (JSON → Building)
   ├── Load parameters (TOML → Params)
   ├── Initialize agents (Building → Agents)
   └── Seed Philox RNG (seed → Per-agent streams)

2. For each timestep (dt = 0.5s):
   ├── Update agent states
   │   ├── Detect stimulus (fire, alarm)
   │   ├── Calculate premovement delay
   │   └── Transition to evacuation
   │
   ├── Calculate flows (Hydraulic mode)
   │   ├── Room → Door → Staircase → Exit
   │   └── Apply jam factors
   │
   ├── ORCA steering (Steering mode)
   │   ├── Compute preferred velocity
   │   ├── Solve ORCA constraints
   │   └── Apply contact forces
   │
   ├── Update positions
   │   ├── Integrate velocity
   │   ├── Handle collisions
   │   └── Update spatial grid
   │
   └── Collect statistics
       ├── Evacuation time
       ├── Flow rates
       └── Density heatmap

3. Output results
   ├── JSON summary (RSET, ASET comparison)
   ├── Evacuation timeline
   └── Density/flow visualizations
```

### Determinism Flow

```
Simulation Seed
      │
      ▼
┌─────────────────┐
│  Global Seed    │  (e.g., 0x12345678)
└─────────────────┘
      │
      ├──────────────────┐
      ▼                  ▼
┌─────────────┐    ┌─────────────┐
│ Agent i     │    │ Agent j     │
│ Key = seed  │    │ Key = seed  │
│     XOR i   │    │     XOR j   │
└─────────────┘    └─────────────┘
      │                  │
      ▼                  ▼
┌─────────────┐    ┌─────────────┐
│ Agent i     │    │ Agent j     │
│ RNG Stream  │    │ RNG Stream  │
└─────────────┘    └─────────────┘
```

---

## Parameter Architecture

```
params/
├── sfpe.toml          # [P1] SFPE hydraulic model
│   ├── door_widths    # Standard door widths
│   ├── flow_rates     # Specific flow rates
│   └── jam_factors    # Congestion multipliers
│
├── weidmann.toml      # [P1] Density-speed relation
│   ├── density_speed  # v = v₀(1 - e^(-K(1-ρ/ρ_max)))
│   └── occupant_class # Weidmann density classes
│
├── profiles.toml      # [P2] Occupant profiles
│   ├── walking_speed  # By age, mobility
│   ├── response_time  # By occupant type
│   └── familiar       # Route familiarity
│
├── orca.toml          # [P3] ORCA parameters (engineering judgment)
│   ├── time_horizon   # τ = 2.0s
│   ├── max_speed      # v_max = 2.0 m/s
│   └── agent_radius   # r = 0.3m
│
└── presets.toml       # [Mixed] Scenario presets
    ├── office_day     # Typical office occupancy
    ├── theater        # Entertainment venue
    └── hospital       # Healthcare facility
```

---

## Dependencies

### External (via CMake FetchContent)

| Library | Version | Purpose |
|---------|---------|---------|
| tomlplusplus | 3.4.0 | TOML parsing |
| spdlog | 1.14.1 | Logging |
| nlohmann/json | 3.11.3 | JSON building format |
| Catch2 | 3.5.2 | Testing |

### Internal Dependencies

```
core/ ─────────────────────────────────┐
  ├── types.hpp (no deps)              │
  ├── errors.hpp (no deps)             │
  ├── logging.hpp (spdlog)             │
  ├── config.hpp (toml++)              │
  ├── params.hpp (toml++)              │
  └── philox.hpp (no deps)             │
         │                             │
         ▼                             ▼
building/ ────────────────┐   sim/
  ├── Building.hpp        │   ├── Agent.hpp
  ├── Floor.hpp           │   ├── ORCA.hpp
  ├── Room.hpp            │   ├── Contact.hpp
  └── Geometry.hpp        │   └── Impatience.hpp
         │                      │
         └──────────┬───────────┘
                    ▼
            hydraulic/
              ├── HydraulicEngine.hpp
              ├── FlowCalculator.hpp
              └── JamModel.hpp
```

---

## Verification Strategy

| Level | Type | Tools | Frequency |
|-------|------|-------|-----------|
| Unit | Module tests | Catch2 | Every commit |
| Determinism | Replay test | Custom harness | CI |
| Golden | SFPE examples | Reference data | Weekly |
| Property | Invariants | Property-based | Weekly |
| RiMEA | Validation cases | RiMEA 4.0 | Phase 4 |

---

## References

- SPEC.md v1.2 - Full specification
- SFPE Handbook 5th Ed. Ch. 59, 64 - Primary source for hydraulic model
- Gwynne & Rosenbaum 2016 - Evacuation modeling
- van den Berg et al. 2011 - ORCA algorithm
- Salmon et al. 2011 - Philox RNG

---

*Last updated: 2026-08-29 (Phase 0 completion)*
