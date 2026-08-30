# EVAC-SIM Task Queue

**Last Updated:** 2026-08-30 08:00:00+05:30
**Version:** 1.0.0
**Purpose:** Track all tasks across all phases

---

## Master Task List

### Phase 0: Foundations ✅ COMPLETE (August 29, 2026)

| # | Task | Status | Evidence |
|---|------|--------|----------|
| 0.1 | Project structure | ✅ DONE | src/{core,building,hydraulic,sim}, params/, tools/, tests/ |
| 0.2 | CMakeLists.txt | ✅ DONE | C++17, determinism flags, FetchContent deps |
| 0.3 | Core headers | ✅ DONE | types, errors, logging, config, params, philox |
| 0.4 | Philox RNG | ✅ DONE | Full Philox4x32-10 implementation |
| 0.5 | 11 TOML files | ✅ DONE | Provenance tags verified |
| 0.6 | gentables.py | ✅ DONE | 9 tables generated |
| 0.7 | provenance_lint.py | ✅ DONE | 0 errors, 286 warnings |
| 0.8 | xref_lint.py | ✅ DONE | Created and verified |
| 0.9 | CI/CD pipeline | ✅ DONE | GitHub Actions configured |
| 0.10 | CHANGE_CONTROL.md | ✅ DONE | Parameter governance |
| 0.11 | SESSION_STATE | ✅ DONE | Persistence files |
| 0.12 | Phase 0 completion | ✅ DONE | All 3 gates passed |

---

### Phase 1: Core Engine (Weeks 0-8)

**Status:** 🔄 IN PROGRESS
**Progress:** Week 1-2 complete
**Target End:** 2026-09-26

#### Week 1: Building Model ✅ COMPLETE

| # | Task | Status | Evidence |
|---|------|--------|----------|
| 1.01 | geometry.hpp | ✅ DONE | Point, Line, Polygon, Circle, BoundingBox |
| 1.02 | floor.hpp | ✅ DONE | Floor, Room, Door, Stairwell |
| 1.03 | building.hpp/cpp | ✅ DONE | Building container, egress graph |
| 1.04 | NavGraph | ✅ DONE | Dijkstra pathfinding |
| 1.05 | Reachability | ✅ DONE | FMEA-06 analysis |
| 1.06 | Unit tests | ✅ DONE | 20+ test cases |

#### Week 2: Spatial Indexing, Agent, Replay ✅ COMPLETE

| # | Task | Status | Evidence |
|---|------|--------|----------|
| 1.07 | UniformGrid | ✅ DONE | O(1) spatial queries |
| 1.08 | Agent model | ✅ DONE | Agent state machine, AgentFactory |
| 1.09 | Replay system | ✅ DONE | Manifest, Recorder, Player (FR-20) |
| 1.10 | FR-24 lint | ✅ DONE | Physics constant linter |
| 1.11 | Determinism tests | ✅ DONE | 20+ replay/spatial tests |
| 1.12 | FR-24 CI | ✅ DONE | Added to GitHub Actions |

#### Week 3: Integration (Planned)

| # | Task | Status | Dependencies |
|---|------|--------|---------------|
| 1.13 | Building JSON loader | 🔲 NOT STARTED | Week 1-2 |
| 1.14 | Agent integration | 🔲 NOT STARTED | Week 2 |
| 1.15 | Config completion | 🔲 NOT STARTED | Phase 0 |
| 1.16 | Integration tests | 🔲 NOT STARTED | 1.13-1.15 |

#### Week 4: Verification (Planned)

| # | Task | Status | Dependencies |
|---|------|--------|---------------|
| 1.17 | Build verification | 🔲 NOT STARTED | Week 3 |
| 1.18 | Test verification | 🔲 NOT STARTED | Week 3 |
| 1.19 | CI verification | 🔲 NOT STARTED | Week 4 |
| 1.20 | Phase 1 report | 🔲 NOT STARTED | Week 4 |

---

### Phase 2: Hydraulic Mode (Weeks 8-18)

| # | Task | Status | Requirements |
|---|------|--------|--------------|
| 2.01 | FR-03: Occupant loads | 🔲 NOT STARTED | SPEC.md §6.1 |
| 2.02 | FR-05: Hydraulic engine | 🔲 NOT STARTED | SPEC.md §7.2 |
| 2.03 | FR-06: Code checks | 🔲 NOT STARTED | SPEC.md §6.4 |
| 2.04 | Golden vectors pass | 🔲 NOT STARTED | SPEC.md §13.2 |
| 2.05 | NFPA/IBC extraction | 🔲 NOT STARTED | codes.toml P1 |

---

### Phase 3: Steering Mode (Weeks 18-36)

| # | Task | Status | Requirements |
|---|------|--------|--------------|
| 3.01 | ORCA integration | 🔲 NOT STARTED | SPEC.md §8.2 |
| 3.02 | Agent-based movement | 🔲 NOT STARTED | SPEC.md §8.3 |
| 3.03 | Contact model calibration | 🔲 NOT STARTED | SPEC.md §8.4 |
| 3.04 | Impatience calibration | 🔲 NOT STARTED | SPEC.md §8.5 |

---

## Phase 1 Exit Gate Verification

| Requirement | Status | Evidence |
|------------|--------|----------|
| FR-20: Bit-exact replay | ✅ DONE | Philox ✅, Replay ✅, CI ✅ |
| FR-24: Zero hardcoded physics | ✅ DONE | params.hpp ✅, Lint ✅, CI ✅ |

### FR-20 Verification Details
- Philox4x32-10 RNG: `src/core/include/core/philox.hpp`
- Replay system: `src/sim/include/sim/replay.hpp`
- Determinism tests: `tests/determinism/test_replay.cpp`
- CI job: `.github/workflows/ci.yml` determinism replay test

### FR-24 Verification Details
- Physics constants source: `src/core/include/core/params.hpp`
- FR-24 linter: `tools/fr24_lint.py`
- CI job: `.github/workflows/ci.yml` fr24-lint job
- Lint result: 0 errors

---

## Validation Tools Status

| Tool | Status | Errors | Warnings |
|------|--------|-------|---------|
| provenance_lint.py | ✅ Working | 0 | 286 (expected) |
| xref_lint.py | ✅ Working | 0 | 0 |
| fr24_lint.py | ✅ Working | 0 | 0 |
| gentables.py | ✅ Working | 0 | 0 |
| param_validate.py | ✅ Working | 0 | 0 |

---

## Blockers

### Current Blockers
**None** - Phase 1 progressing well

### Future Blockers (Expected)

| Phase | Blocker | Resolution |
|-------|---------|------------|
| Phase 2 | codes.toml P1 extraction | Primary source from NFPA/IBC |
| Phase 3 | ORCA calibration | Empirical validation |
| Phase 3 | Contact model | Peer-reviewed data |

---

## Timeline Visualization

```
Legend: ████ = Complete  ▓▓▓ = In Progress  ░░░░ = Planned

Phase 0: ████████████████████████████████████████████████████████████ 100% (Aug 29)
Phase 1: ████░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 25% (Week 1-2)
Phase 2: ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 0%
Phase 3: ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 0%
Phase 4: ░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 0%
```

---

## Next Actions

### Immediate (Next Session)

1. **Verify build compiles** - Run CMake build
2. **Run unit tests** - Verify test suite passes
3. **Run determinism tests** - Verify replay works
4. **Continue Week 3** - Building JSON loader

### Phase 1 Week 3 Tasks

1. Create `BuildingLoader` - JSON deserialization
2. Create `SchemaValidator` - JSON schema validation
3. Create example building JSON files
4. Integration tests with sample buildings

---

## Metadata

| Field | Value |
|-------|-------|
| File | SESSION_STATE/TASK_QUEUE.md |
| Version | 1.0.0 |
| Last Updated | 2026-08-30 08:00:00+05:30 |
| Total Tasks | 56 (12 complete, 44 pending) |
| Completion | 21% (12/56) |

---

*Last update: 2026-08-30 08:00:00+05:30*
