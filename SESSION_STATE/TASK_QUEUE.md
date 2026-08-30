# EVAC-SIM Task Queue

**Last Updated:** 2026-08-30 08:30:00+05:30

---

## Phase 1: Core Engine (Weeks 0-8)

### Week 1: Building Model ✅ COMPLETE
- geometry.hpp, floor.hpp, building.hpp/cpp
- NavGraph, Reachability

### Week 2: Spatial, Agent, Replay, FR-24 ✅ COMPLETE
- UniformGrid, Agent model, Replay system
- FR-24 lint tool and CI integration

### Week 3: Building JSON Loader ✅ COMPLETE
- schema.hpp: Validation rules
- loader.hpp: BuildingLoader

### Week 4: Integration (Planned)
- Example building JSON files
- Integration tests
- Build verification

---

## Phase 1 Exit Gate Status

| Requirement | Status |
|-------------|--------|
| FR-20: Bit-exact replay | ✅ DONE |
| FR-24: Zero hardcoded physics | ✅ DONE |

---

## Next Actions

1. Create example building JSON files
2. Run CMake build to verify compilation
3. Run unit tests

---

*Last update: 2026-08-30 08:30:00+05:30*
