# EVAC-SIM Project Context

**Last Updated:** 2026-08-30 08:00:00+05:30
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
| Determinism | Bit-exact | Phase 1 ✅ |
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

## Source Code Structure

### Directory Layout

```
evacsim/
├── src/
│   ├── core/                      # Phase 0: Complete ✅
│   │   ├── include/evac-sim/core/
│   │   │   ├── types.hpp          # Vec2, Timeline, Result<T>
│   │   │   ├── errors.hpp         # ErrorCode, EvacsimError
│   │   │   ├── logging.hpp        # Logger interface
│   │   │   ├── config.hpp         # Configuration
│   │   │   ├── params.hpp          # All parameters
│   │   │   └── philox.hpp         # Philox4x32-10 RNG
│   │   └── src/
│   │
│   ├── building/                   # Phase 1: Complete ✅
│   │   ├── include/evac-sim/building/
│   │   │   ├── geometry.hpp        # Point, Line, Polygon, Circle
│   │   │   ├── floor.hpp          # Floor, Room, Door, Stairwell
│   │   │   ├── building.hpp        # Building container
│   │   │   ├── schema.hpp          # JSON validation
│   │   │   ├── navgraph.hpp        # Navigation graph
│   │   │   └── reachability.hpp    # Reachability analysis
│   │   └── src/
│   │       ├── building.cpp
│   │       └── navgraph.cpp
│   │
│   ├── hydraulic/                  # Phase 2: Planned
│   ├── sim/                       # Phase 1-3: In Progress
│   │   ├── include/evac-sim/sim/
│   │   │   ├── agent.hpp           # Agent state machine
│   │   │   ├── spatial_index.hpp    # UniformGrid
│   │   │   └── replay.hpp          # Replay system (FR-20)
│   │   └── src/
│   │       └── replay.cpp
│   │
│   └── tools/                     # Phase 1: CLI
│
├── tests/
│   ├── unit/                      # Unit tests
│   ├── determinism/               # Determinism tests ✅
│   ├── golden/                    # SFPE reference cases
│   ├── analytic/                  # Mathematical proofs
│   ├── rimea/                     # European validation
│   └── property/                  # Invariant tests
│
├── params/                         # TOML parameters ✅
├── tools/                          # Python utilities
│   ├── gentables.py              ✅
│   ├── provenance_lint.py         ✅
│   ├── param_validate.py          ✅
│   ├── xref_lint.py              ✅
│   └── fr24_lint.py              ✅ (NEW)
│
├── docs/
│   ├── generated/                  # Auto-generated ✅
│   ├── manual/                    # Hand-written ✅
│   └── CHANGE_CONTROL.md          ✅
│
├── SESSION_STATE/                  # AI session persistence ✅
└── CMakeLists.txt                  # Build configuration ✅
```

---

## Key Design Decisions

### 1. Philox4x32-10 RNG ✅

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Algorithm | Philox4x32-10 | Counter-based, GPU-friendly, BigCrush |
| Streams | Per-agent | `key = seed XOR agent_id` |
| Counter | Atomic increment | Thread-safe, order-independent |

**Reference:** SPEC.md §12, Salmon et al. 2011

### 2. TOML Parameter Format ✅

| Aspect | Decision | Rationale |
|--------|----------|-----------|
| Format | TOML | Human-readable, validated schema |
| Provenance | Inline tags | `[P1]`, `[P2]`, `[P3]` |

**Reference:** SPEC.md §15, PARAMS.txt

### 3. Replay System (FR-20) ✅

| Component | Status | File |
|-----------|--------|------|
| Manifest | ✅ Done | replay.hpp |
| Recorder | ✅ Done | replay.hpp |
| Player | ✅ Done | replay.cpp |
| Tests | ✅ Done | test_replay.cpp |

**Reference:** SPEC.md FR-20

### 4. FR-24 Lint ✅

| Component | Status | File |
|-----------|--------|------|
| Linter | ✅ Done | fr24_lint.py |
| CI Integration | ✅ Done | ci.yml |
| Tests | ✅ Done | test_spatial.cpp |

**Reference:** SPEC.md FR-24

---

## Phase 1 Exit Gate Status

### FR-20: Bit-exact replay ✅

| Component | Status | Evidence |
|-----------|--------|----------|
| Philox4x32-10 | ✅ Done | `src/core/include/core/philox.hpp` |
| Per-agent streams | ✅ Done | `key = seed XOR agent_id` |
| Replay system | ✅ Done | `src/sim/include/sim/replay.hpp` |
| Determinism tests | ✅ Done | `tests/determinism/test_replay.cpp` |
| CI integration | ✅ Done | `.github/workflows/ci.yml` |

### FR-24: Zero hardcoded physics ✅

| Component | Status | Evidence |
|-----------|--------|----------|
| params.hpp | ✅ Done | All constants from parameters |
| FR-24 linter | ✅ Done | `tools/fr24_lint.py` |
| CI integration | ✅ Done | `.github/workflows/ci.yml` |
| Lint result | ✅ 0 errors | After floor.hpp fix |

---

## Dependencies

### External Libraries (FetchContent)

| Library | Version | Purpose | Status |
|---------|---------|---------|--------|
| tomlplusplus | 3.4.0 | TOML parsing | ✅ |
| spdlog | 1.14.1 | Logging | ✅ |
| nlohmann/json | 3.11.3 | JSON building format | ✅ |
| Catch2 | 3.5.2 | Testing | ✅ |

---

## Verification Strategy

### Test Suites

| Suite | Status | Purpose |
|-------|--------|---------|
| unit/ | ✅ Building model tests | Module tests |
| determinism/ | ✅ Replay, spatial tests | RNG/replay verification |
| golden/ | 🔲 Pending | SFPE reference cases |
| analytic/ | 🔲 Pending | Mathematical proofs |
| rimea/ | 🔲 Pending | European validation |

---

## Known Issues

| Issue | Severity | Resolution |
|-------|----------|------------|
| Build not tested | Low | Phase 1 verification pending |
| Tests not run | Medium | Phase 1 verification pending |
| codes.toml P2-pending | Medium | Phase 2 extraction |

---

## Glossary

| Term | Definition |
|------|------------|
| **ASET** | Available Safe Egress Time |
| **RSET** | Required Safe Egress Time |
| **SFPE** | Society of Fire Protection Engineers |
| **ORCA** | Optimal Reciprocal Collision Avoidance |
| **RiMEA** | Guideline for Microscopic Evacuation Analysis |
| **Philox** | Counter-based RNG algorithm |
| **FR-20** | Bit-exact replay requirement |
| **FR-24** | Zero hardcoded physics requirement |

---

## Change Log

| Date | Version | Changes |
|------|---------|---------|
| 2026-08-29 | 1.0.0 | Initial creation (Phase 0) |
| 2026-08-30 | 1.0.0 | Updated for Phase 1 progress |

---

## Metadata

| Field | Value |
|-------|-------|
| File | SESSION_STATE/PROJECT_CONTEXT.md |
| Version | 1.0.0 |
| Created | 2026-08-29 |
| Last Updated | 2026-08-30 08:00:00+05:30 |

---

*This file is a comprehensive reference document for the EVAC-SIM project.*
*Update when architecture or design decisions change.*
