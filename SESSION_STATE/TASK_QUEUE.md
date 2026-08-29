# Task Queue

**Last Updated:** August 29, 2026

## Phase 0: Foundations (Weeks 1-2)

| Task | Status | Notes |
|------|--------|-------|
| Project structure | ✅ DONE | Created src/{core,building,hydraulic,sim}, params/, tools/, tests/ |
| CMakeLists.txt | ✅ DONE | C++17, determinism flags, FetchContent deps |
| Core headers | ✅ DONE | types, errors, logging, config, params, philox |
| Philox RNG | ✅ DONE | Full Philox4x32-10 implementation |
| 11 TOML files | ✅ DONE | Copied from scaffold |
| gentables.py | ✅ DONE | 9 tables generated |
| provenance_lint.py | ✅ DONE | 0 errors, verified |
| param_validate.py | ✅ DONE | Available |
| xref_lint.py | ✅ DONE | Created and verified |
| CI/CD pipeline | ✅ DONE | GitHub Actions copied |
| README.md | ✅ DONE | Project documentation |
| LICENSE | ✅ DONE | Apache 2.0 |
| SESSION_STATE | ✅ DONE | Persistence files |
| CMake build | ⏳ PENDING | Need to verify compiles |
| Tests compile | ⏳ PENDING | Need to verify |
| Phase 0 exit gates | ⏳ PENDING | Provenance & xref pass; build/tests pending |
| CHANGE_CONTROL.md | ⏳ PENDING | Per Appendix D |
| Phase 0 completion | ⏳ PENDING | After all gates pass |

## Phase 1: Core (Weeks 3-6)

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

## Phase 2: Hydraulic Mode (Weeks 7-11)

| Task | Status | Dependencies |
|------|--------|---------------|
| FR-03: Occupant loads | 🔲 NOT STARTED | Phase 1 |
| FR-05: Hydraulic engine | 🔲 NOT STARTED | Phase 2 |
| FR-06: Code checks | 🔲 NOT STARTED | Phase 2 |
| Golden vectors pass | 🔲 NOT STARTED | Phase 2 |
| NFPA/IBC extraction | 🔲 NOT STARTED | Phase 2 |

## Blockers

1. **CMake build verification** - Need to verify evacsim compiles
2. **Test verification** - Need to verify tests pass
3. **codes.toml extraction** - Blocked on Phase 2

## Notes

- codes.toml is PENDING extraction (Phase 2)
- orca/contact/impatience are P3 uncalibrated (Phase 3)
- All TOML files have provenance tags
