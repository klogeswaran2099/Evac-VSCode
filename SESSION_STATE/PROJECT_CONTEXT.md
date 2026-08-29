# EVAC-SIM Project Context

**Last Updated:** 2026-08-29 23:00:00+05:30
**Version:** 1.0.0
**Purpose:** Comprehensive reference for project architecture, design decisions, and technical context

---

## Project Overview

### Project Name
**EVAC-SIM** - Building Evacuation Simulator

### Project Type
Scientific computing / Life-safety simulation software

### Project Purpose
A high-performance crowd evacuation simulator for performance-based life-safety analysis, designed to support building code compliance verification.

### Target Users
1. **Fire safety engineers** - Performance-based design compliance
2. **Building officials** - Code compliance verification
3. **Researchers** - Evacuation dynamics study
4. **Architects** - Design optimization

### Target Performance
| Metric | Target | Verified |
|--------|--------|----------|
| Agents | 10,000+ | Phase 4 |
| Frame rate | 60 FPS | Phase 4 |
| Determinism | Bit-exact | Phase 1 |
| Accuracy | ±5% vs SFPE | Phase 2 |

---

## Two-Mode Architecture

### Mode 1: Hydraulic Mode
**Purpose:** Compliance calculations per SFPE guidelines

**Characteristics:**
- Network-flow model (rooms as nodes, doors as edges)
- Deterministic outputs
- Fast computation
- SFPE Handbook 5th Ed. lineage

**Use Cases:**
- Building code compliance
- Fire safety engineering reports
- Standard scenarios

**Reference:** SPEC.md §7.2, Gwynne & Rosenbaum 2016

### Mode 2: Steering Mode
**Purpose:** Realistic RSET estimation

**Characteristics:**
- Agent-based simulation
- ORCA velocity obstacles
- Individual behavior models
- Contact and impatience

**Use Cases:**
- RSET/ASET comparison
- Complex scenarios
- Research applications

**Reference:** SPEC.md §8.2, van den Berg et al. 2011

---

## Architecture Layers

```
┌─────────────────────────────────────────────────────────────┐
│                    Application Layer                        │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐       │
│  │    CLI      │  │   Config    │  │   Logger    │       │
│  └─────────────┘  └─────────────┘  └─────────────┘       │
├─────────────────────────────────────────────────────────────┤
│                    Core Infrastructure                      │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐       │
│  │   Types     │  │   Errors    │  │   Params    │       │
│  └─────────────┘  └─────────────┘  └─────────────┘       │
│  ┌─────────────┐  ┌─────────────┐                        │
│  │   Philox    │  │  Config     │                        │
│  └─────────────┘  └─────────────┘                        │
├─────────────────────────────────────────────────────────────┤
│                    Simulation Engine                        │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐       │
│  │  Building   │  │  Hydraulic  │  │   Steering  │       │
│  │   Model     │  │   Engine    │  │   Engine    │       │
│  └─────────────┘  └─────────────┘  └─────────────┘       │
├─────────────────────────────────────────────────────────────┤
│                    Verification Layer                       │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐       │
│  │   Tests     │  │  Determinism│  │   Golden    │       │
│  │             │  │   Checks    │  │   Vectors   │       │
│  └─────────────┘  └─────────────┘  └─────────────┘       │
└─────────────────────────────────────────────────────────────┘
```

---

## Source Code Structure

### Directory Layout

```
evacsim/
├── src/
│   ├── core/                      # Phase 0: Complete
│   │   ├── include/evac-sim/core/ # Public headers
│   │   │   ├── types.hpp          # Vec2, Timeline, Result<T>
│   │   │   ├── errors.hpp         # ErrorCode, EvacsimError
│   │   │   ├── logging.hpp        # Logger interface
│   │   │   ├── config.hpp         # Configuration
│   │   │   ├── params.hpp         # All parameters
│   │   │   └── philox.hpp         # Philox4x32-10 RNG
│   │   └── src/                   # Implementations
│   │       ├── config.cpp
│   │       ├── errors.cpp
│   │       ├── logging.cpp
│   │       ├── params.cpp
│   │       └── philox.cpp
│   │
│   ├── building/                   # Phase 2: Building model
│   │   ├── include/evac-sim/building/
│   │   │   ├── Building.hpp       # Building container
│   │   │   ├── Floor.hpp         # Floor level
│   │   │   ├── Room.hpp          # Room geometry
│   │   │   └── Geometry.hpp      # Primitives
│   │   └── src/
│   │       ├── Building.cpp
│   │       ├── Floor.cpp
│   │       ├── Room.cpp
│   │       └── Geometry.cpp
│   │
│   ├── hydraulic/                  # Phase 2: SFPE engine
│   │   ├── include/evac-sim/hydraulic/
│   │   │   ├── HydraulicEngine.hpp
│   │   │   ├── FlowCalculator.hpp
│   │   │   └── JamModel.hpp
│   │   └── src/
│   │       ├── HydraulicEngine.cpp
│   │       ├── FlowCalculator.cpp
│   │       └── JamModel.cpp
│   │
│   ├── sim/                       # Phase 3: Agent simulation
│   │   ├── include/evac-sim/sim/
│   │   │   ├── Agent.hpp
│   │   │   ├── ORCA.hpp
│   │   │   ├── Contact.hpp
│   │   │   └── Impatience.hpp
│   │   └── src/
│   │       ├── Agent.cpp
│   │       ├── ORCA.cpp
│   │       ├── Contact.cpp
│   │       └── Impatience.cpp
│   │
│   └── tools/                     # Phase 1: CLI
│       └── src/
│           └── main.cpp
│
├── tests/
│   ├── unit/                      # Module tests
│   ├── determinism/               # RNG verification
│   ├── golden/                    # SFPE reference cases
│   ├── analytic/                  # Mathematical proofs
│   ├── rimea/                     # European validation
│   └── property/                  # Invariant tests
│
├── params/                        # TOML parameters
│   ├── sfpe.toml                  # [P1] SFPE model
│   ├── weidmann.toml              # [P1] Density-speed
│   ├── profiles.toml              # [P2] Occupant profiles
│   ├── premovement.toml           # [P2] Response times
│   ├── sleeping.toml              # [P2] Arousal model
│   ├── notification.toml          # [P1/P2] Delays
│   ├── orca.toml                 # [P3] ORCA params
│   ├── contact.toml               # [P3] Contact model
│   ├── impatience.toml            # [P3] Impatience
│   ├── codes.toml                 # [P2-pending] Building codes
│   └── presets.toml               # [Mixed] Scenarios
│
├── tools/                         # Python utilities
│   ├── gentables.py              # Generate spec tables
│   ├── provenance_lint.py         # Tag checker
│   ├── param_validate.py         # TOML validator
│   └── xref_lint.py              # Cross-ref checker
│
├── docs/
│   ├── generated/                  # Auto-generated
│   ├── manual/                    # Hand-written
│   └── CHANGE_CONTROL.md         # Governance
│
├── SESSION_STATE/                 # AI session persistence
│   ├── CURRENT_SESSION.md
│   ├── TASK_QUEUE.md
│   ├── PROJECT_CONTEXT.md         # This file
│   └── RECOVERY.md
│
├── CMakeLists.txt                  # Root build config
├── .clang-format                  # Code formatting
├── .gitignore                     # Git ignore
├── README.md                      # Project readme
├── LICENSE                        # Apache 2.0
└── CONTRIBUTING.md                # Contribution guide
```

---

## Key Design Decisions

### 1. Philox4x32-10 RNG

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Algorithm | Philox4x32-10 | Counter-based, GPU-friendly, passes BigCrush |
| Streams | Per-agent | `key = seed XOR agent_id` |
| Counter | Atomic increment | Thread-safe, order-independent |
| Float conversion | Knuth's method | `x >> 8 * (1/2^24)` |

**Why not other RNGs?**
| RNG | Reason for Rejection |
|-----|---------------------|
| MT19937 | Global state, not thread-safe |
| WELL512 | Global state, not GPU-friendly |
| XORWOW | GPU-friendly but less proven |
| ARS | Good but newer, less studied |

**Reference:** Salmon et al. 2011, SPEC.md §12

### 2. TOML Parameter Format

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Format | TOML | Human-readable, validated schema |
| Provenance | Inline tags | `[P1]`, `[P2]`, `[P3]` |
| Validation | Schema + custom | param_validate.py |
| Loading | toml++ library | C++17, header-only |

**Provenance Schema:**
```toml
# [P1] - Primary source in hand
flow_rate = 0.91  # SFPE Handbook 5th Ed. Table 4-3 [P1]

# [P2] - Secondary sources
walking_speed = 1.2  # Pauls 1980, Fruin 1971 [P2]

# [P3] - Engineering judgment
orca_horizon = 2.0  # Calibrated value [P3]
```

**Reference:** SPEC.md §15, PARAMS.txt

### 3. CMake Build System

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Standard | C++17 | Modern features, wide compiler support |
| Dependencies | FetchContent | No external package managers |
| Tests | Catch2 | Header-only, modern |
| Determinism | Compiler flags | `-fno-fast-math -ffp-contract=off` |

**Reference:** SPEC.md §10

### 4. SI Units Only

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Length | Meters (m) | Engineering standard |
| Time | Seconds (s) | Consistency with physics |
| Speed | m/s | Derived from above |
| Density | persons/m² | Engineering standard |

**Why no imperial?**
- Avoids confusion in calculations
- Engineering publications use SI
- International standard

**Reference:** SPEC.md §2.1

### 5. Error Handling

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Pattern | Result<T> | Explicit, no exceptions |
| Collection | ErrorCollector | Aggregate errors |
| Severity | 5 levels | Debug, Info, Warning, Error, Critical |
| Codes | Hex ranges | Easy categorization |

**Error Code Ranges:**
| Range | Category |
|-------|----------|
| 0x1xxx | Configuration |
| 0x2xxx | Parameters |
| 0x3xxx | Building model |
| 0x4xxx | Simulation |
| 0x5xxx | I/O |
| 0xFFFF | Internal |

**Reference:** src/core/include/core/errors.hpp

### 6. Two-Mode Simulation

| Mode | When to Use | Output |
|------|-------------|--------|
| Hydraulic | Compliance, standard scenarios | RSET, flow rates |
| Steering | Research, complex scenarios | Trajectories, RSET |

**Hybrid Mode (Phase 3):**
- Start with hydraulic (fast)
- Transition to steering at congestion

**Reference:** SPEC.md §1.2

---

## Dependencies

### External Libraries (FetchContent)

| Library | Version | Purpose | License |
|---------|---------|---------|---------|
| tomlplusplus | 3.4.0 | TOML parsing | MIT |
| spdlog | 1.14.1 | Logging | BSD |
| nlohmann/json | 3.11.3 | JSON building format | MIT |
| Catch2 | 3.5.2 | Testing |BSL-1.0 |

### Internal Dependencies

```
core (no external deps except optional)
├── types.hpp      → None
├── errors.hpp     → None
├── logging.hpp    → spdlog
├── config.hpp     → toml++
├── params.hpp     → toml++
└── philox.hpp     → None

building
├── Building.hpp   → core/types.hpp
├── Floor.hpp      → core/types.hpp
├── Room.hpp       → core/types.hpp
└── Geometry.hpp   → core/types.hpp

hydraulic
├── HydraulicEngine.hpp → building
├── FlowCalculator.hpp → params/sfpe.toml
└── JamModel.hpp      → params/sfpe.toml

sim
├── Agent.hpp      → core/types.hpp, building
├── ORCA.hpp       → params/orca.toml
├── Contact.hpp    → params/contact.toml
└── Impatience.hpp → params/impatience.toml
```

---

## Verification Strategy

### Test Pyramid

```
                    ┌─────────────┐
                    │   System    │  ← End-to-end, RiMEA
                   ┌┴─────────────┴┐
                  ┌┴───────────────┴┐
                  │    Integration   │  ← Module integration
                 ┌┴─────────────────┴┐
                ┌┴───────────────────┴┐
                │      Unit          │  ← Individual functions
               ┌┴───────────────────┴┐
              ┌┴─────────────────────┴┐
              │   Determinism          │  ← RNG, replay
             ┌┴───────────────────────┴┐
            ┌┴─────────────────────────┴┐
            │    Property-based          │  ← Invariants
           ┌┴───────────────────────────┴┐
          ┌┴─────────────────────────────┴┐
          │        Golden                  │  ← Reference data
```

### Test Suites

| Suite | Purpose | Target | Frequency |
|-------|---------|--------|-----------|
| determinism/ | RNG verification | 100% pass | Every commit |
| unit/ | Module tests | 90% coverage | Every PR |
| golden/ | SFPE reference | All pass | Weekly |
| analytic/ | Math proofs | All pass | Weekly |
| rimea/ | Validation | 100% pass | Phase 4 |
| property/ | Invariants | All pass | Weekly |

**Reference:** SPEC.md §13

---

## Known Issues and Limitations

### Phase 0 Limitations

| Issue | Severity | Resolution |
|-------|----------|------------|
| codes.toml is P2-pending | Medium | Primary extraction in Phase 2 |
| ORCA params are P3 | Medium | Calibration in Phase 3 |
| Contact model is P3 | Medium | Peer-reviewed data in Phase 3 |
| Build not tested | Low | CMake configures, build pending |

### Phase 1 Limitations

| Issue | Severity | Resolution |
|-------|----------|------------|
| No building model | Blocking | Implement in Phase 1 |
| No spatial indexing | Blocking | Implement in Phase 1 |
| No agent model | Blocking | Implement in Phase 1 |

### Phase 2 Limitations

| Issue | Severity | Resolution |
|-------|----------|------------|
| NFPA/IBC extraction needed | Blocking | Primary source extraction |
| codes.toml P1 extraction | Blocking | Manual extraction |

### Phase 3 Limitations

| Issue | Severity | Resolution |
|-------|----------|------------|
| ORCA calibration | Blocking | Empirical validation |
| Contact calibration | Blocking | Peer-reviewed data |
| Impatience calibration | Blocking | Behavioral study |

---

## Compliance Considerations

### Safety-Critical Output

When producing compliance-labeled output:
1. ❌ Exclude all [P3] parameters
2. ❌ Exclude [P2] parameters without primary verification
3. ✅ Include provenance census in report
4. ✅ Flag any extrapolated values
5. ✅ Document withdrawn-datasets acknowledgment (Pauls, Fruin)

### Parameter Provenance Rules

| Tag | Use in Compliance Output | Action Required |
|-----|-------------------------|----------------|
| [P1] | ✅ Yes | None |
| [P2] | ⚠️ Yes if verified | Primary source extraction |
| [P3] | ❌ No | Cannot use |
| [P2-pending] | ❌ No | Must complete extraction |

**Reference:** docs/CHANGE_CONTROL.md, SPEC.md §15

---

## References

### Primary Sources

1. **SFPE Handbook of Fire Protection Engineering** 5th Ed., 2016
   - Chapters 59, 64
   - Primary source for hydraulic model

2. **Gwynne, S. & Rosenbaum, E.** (2016)
   - Evacuation modeling
   - Hydraulic model lineage

3. **van den Berg, J. et al.** (2011)
   - "Reciprocal Velocity Obstacles for Real-Time Multi-Agent Navigation"
   - ORCA algorithm

4. **Salmon, J. et al.** (2011)
   - "Parallel Random Numbers: As Easy as 1, 2, 3"
   - Philox RNG

### Secondary Sources (Pending P1 Extraction)

1. **Pauls, J.** (1980)
   - Walking speeds
   - Evacuation times

2. **Fruin, J.** (1971)
   - Density-speed relationship
   - **NOTE:** Fruin data withdrawn per NFPA guidance

3. **Weidmann, U.** (1993)
   - Density-speed relationship

### Standards and Regulations

1. **NFPA 101** - Life Safety Code
2. **IBC** - International Building Code
3. **ISO 7240** - Fire detection/alarm systems
4. **RiMEA 4.0** - European evacuation validation

---

## Code Conventions

### Naming Conventions

| Type | Convention | Example |
|------|------------|---------|
| Classes | PascalCase | `class EvacsimError` |
| Structs | PascalCase | `struct Vec2` |
| Enums | PascalCase | `enum class ErrorCode` |
| Enum values | PascalCase | `ErrorCode::None` |
| Functions | snake_case | `load_params()` |
| Variables | snake_case | `agent_count` |
| Constants | SCREAMING_SNAKE | `MAX_AGENTS` |
| Member variables | trailing_ | `position_` |
| Private variables | trailing_ | `counter_` |

### File Organization

| Content | Location |
|---------|----------|
| Public headers | `include/evac-sim/` |
| Implementation | `src/*/src/` |
| Tests | `tests/*/` |
| Tools | `tools/` |

### Documentation Style

```cpp
/**
 * @brief Brief description of the function.
 *
 * Detailed description of what the function does,
 * including any important caveats or notes.
 *
 * @param param1 Description of first parameter.
 * @param param2 Description of second parameter.
 * @return Description of return value.
 * @throws ErrorCode::InvalidParameter If parameters are invalid.
 */
Result<T> function_name(Type1 param1, Type2 param2);
```

---

## Glossary

| Term | Definition |
|------|------------|
| **ASET** | Available Safe Egress Time |
| **RSET** | Required Safe Egress Time |
| **SFPE** | Society of Fire Protection Engineers |
| **ORCA** | Optimal Reciprocal Collision Avoidance |
| **RiMEA** | Guideline for Microscopic Evacuation Analysis |
| **IBC** | International Building Code |
| **NFPA** | National Fire Protection Association |
| **Weidmann** | Density-speed relationship model |
| **Philox** | Counter-based RNG algorithm |
| **TOML** | Tom's Obvious Minimal Language |
| **Catch2** | C++ testing framework |

---

## Change Log

| Date | Version | Changes |
|------|---------|---------|
| 2026-08-29 | 1.0.0 | Initial creation (Phase 0) |

---

## Metadata

| Field | Value |
|-------|-------|
| File | SESSION_STATE/PROJECT_CONTEXT.md |
| Version | 1.0.0 |
| Created | 2026-08-29 |
| Last Updated | 2026-08-29 23:00:00+05:30 |
| Total Sections | 15 |
| Lines | ~500 |

---

*This file is a comprehensive reference document for the EVAC-SIM project.*
*Update when architecture or design decisions change.*
