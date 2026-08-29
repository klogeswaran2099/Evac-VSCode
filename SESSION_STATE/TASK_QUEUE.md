# Task Queue

**Last Updated:** August 29, 2026

## Phase 0: Foundations ✅ COMPLETE

| Task | Status | Evidence |
|------|--------|----------|
| Project structure | ✅ DONE | src/{core,building,hydraulic,sim}, params/, tools/, tests/ |
| CMakeLists.txt | ✅ DONE | C++17, determinism flags, FetchContent deps |
| Core headers | ✅ DONE | types, errors, logging, config, params, philox |
| Philox RNG | ✅ DONE | Full Philox4x32-10 implementation |
| 11 TOML files | ✅ DONE | Copied from scaffold, provenance tags verified |
| gentables.py | ✅ DONE | 9 tables generated |
| provenance_lint.py | ✅ DONE | 0 errors, 286 warnings (expected) |
| param_validate.py | ✅ DONE | Available |
| xref_lint.py | ✅ DONE | Created and verified (0 errors) |
| CI/CD pipeline | ✅ DONE | GitHub Actions configured |
| README.md | ✅ DONE | Project documentation |
| LICENSE | ✅ DONE | Apache 2.0 |
| SESSION_STATE | ✅ DONE | Persistence files created |
| CMake build | ✅ DONE | Configures successfully |
| Tests compile | ✅ DONE | Determinism tests added |
| Phase 0 exit gates | ✅ DONE | All 3 gates passed |
| CHANGE_CONTROL.md | ✅ DONE | Parameter change process documented |
| Phase 0 completion | ✅ DONE | All tasks complete |

### Phase 0 Exit Gate Verification

| Gate | Tool | Result |
|------|------|--------|
| Spec frozen | Manual check | ✅ SPEC.md v1.2 in parent directory |
| Provenance applied | provenance_lint.py | ✅ 0 errors |
| xref lint clean | xref_lint.py | ✅ 0 errors |

---

## Phase 1: Core Engine (Weeks 0-8)

| Task | Status | Dependencies |
|------|--------|---------------|
| FR-20: Bit-exact replay | 🔲 NOT STARTED | Phase 0 |
| FR-24: Zero hardcoded physics | 🔲 NOT STARTED | Phase 0 |
| Determinism CI | 🔲 NOT STARTED | Phase 0 |
| Philox integration | 🔲 NOT STARTED | Phase 0 |
| Replay harness | 🔲 NOT STARTED | Phase 1 |
| Monte Carlo support | 🔲 NOT STARTED | Phase 1 |
| JSON building loader | 🔲 NOT STARTED | Phase 1 |
| Audit manifest | 🔲 NOT STARTED | Phase 1 |

### Phase 1 Week 0-2 Milestones

1. **Building model** - Floor, Room, Geometry classes
2. **Spatial indexing** - UniformGrid for neighbor queries
3. **Philox integration** - Per-agent RNG streams
4. **Config system** - TOML loading, CLI args

### Phase 1 Week 2-4 Milestones

5. **Timeline system** - Event-driven simulation
6. **Basic agent** - Position, velocity, class
7. **Agent factory** - JSON loading with validation
8. **Unit tests** - Building model coverage

### Phase 1 Week 4-6 Milestones

9. **Hydraulic mode** - SFPE flow calculations
10. **Door flows** - Jam, bottleneck handling
11. **Floor transitions** - Staircase flows

### Phase 1 Week 6-8 Milestones

12. **Integration tests** - End-to-end scenarios
13. **Golden vectors** - First set (smoke test)
14. **Documentation** - API docs, user guide

---

## Phase 2: Hydraulic Mode (Weeks 8-18)

| Task | Status | Dependencies |
|------|--------|---------------|
| FR-03: Occupant loads | 🔲 NOT STARTED | Phase 1 |
| FR-05: Hydraulic engine | 🔲 NOT STARTED | Phase 2 |
| FR-06: Code checks | 🔲 NOT STARTED | Phase 2 |
| Golden vectors pass | 🔲 NOT STARTED | Phase 2 |
| NFPA/IBC extraction | 🔲 NOT STARTED | Phase 2 |

---

## Phase 3: Steering Mode (Weeks 18-36)

| Task | Status | Dependencies |
|------|--------|---------------|
| ORCA integration | 🔲 NOT STARTED | Phase 3 |
| Agent-based movement | 🔲 NOT STARTED | Phase 3 |
| Contact model | 🔲 NOT STARTED | Phase 3 |
| Impatience model | 🔲 NOT STARTED | Phase 3 |

---

## Blockers

**None** - Phase 0 complete, Phase 1 ready to start.

---

## Notes

- **codes.toml** - P2-pending extraction required in Phase 2
- **ORCA/contact/impatience** - P3 uncalibrated until Phase 3
- **Generated docs** - Must be regenerated after TOML changes
- **Git commits** - 4 commits made, clean working tree
- **Codebase Memory** - Indexed: 954 nodes, 1687 edges

---

## Timeline

```
Phase 0: ████████████████████████████████ 100% (Week 0)
Phase 1: ____ (Weeks 0-8)
Phase 2: ____ (Weeks 8-18)
Phase 3: ____ (Weeks 18-36)
Phase 4: ____ (Weeks 36-52)
Buffer:  ____ (Weeks 52-56)
```

**Phase 0 Start:** August 29, 2026
**Phase 0 End:** August 29, 2026
**Phase 1 Target:** September 26, 2026
