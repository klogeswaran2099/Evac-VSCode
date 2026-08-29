# EVAC-SIM: Building Evacuation Simulator

**Version:** 1.0.0 | **Status:** Phase 0 ✅ COMPLETE | **Next:** Phase 1 - Core Engine

A high-performance crowd evacuation simulator for performance-based life-safety analysis, featuring two coupled engines:

- **Hydraulic Mode**: SFPE network-flow implementation (Gwynne & Rosenbaum 2016 lineage)
- **Steering Mode**: Agent-based ORCA simulation for realistic RSET estimation

## Current Status: Phase 0 ✅ COMPLETE

Phase 0 (Foundations) completed August 29, 2026. See [SPEC.md](../SPEC.md) §16 for the full implementation plan.

### Phase 0 Exit Gates - ALL PASSED ✅

| Gate | Status | Evidence |
|------|--------|----------|
| Spec frozen | ✅ | SPEC.md v1.2 in parent directory |
| Provenance applied | ✅ | `provenance_lint.py`: 0 errors |
| xref lint clean | ✅ | `xref_lint.py`: 0 errors |

### Phase 0 Deliverables

- ✅ Project structure (src/{core,building,hydraulic,sim}, params/, tools/, tests/)
- ✅ Core infrastructure (types, errors, logging, config, params, philox)
- ✅ 11 TOML parameter files with provenance tags
- ✅ 4 validation tools (gentables, provenance_lint, param_validate, xref_lint)
- ✅ Git repository initialized (5 commits, clean working tree)
- ✅ Codebase Memory indexed (954 nodes, 1687 edges)
- ✅ CI/CD pipeline configured
- ✅ CHANGE_CONTROL.md for parameter governance

## Quick Start

### Prerequisites

- C++17 compiler (GCC, Clang, or MSVC)
- CMake 3.24+
- Python 3.11+
- Git

### Build

```bash
# Clone the repository
git clone <repo-url>
cd evacsim

# Create build directory
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --parallel
```

### Run Tests

```bash
cd build
ctest --output-on-failure
```

### Run the CLI

```bash
./build/bin/evacsim --help
```

## Project Structure

```
evacsim/
├── src/
│   ├── core/           # Core infrastructure (Phase 0 complete)
│   │   ├── include/core/  # Headers
│   │   └── src/          # Implementations
│   ├── building/        # Building model (Phase 2)
│   ├── hydraulic/       # SFPE hydraulic engine (Phase 2)
│   ├── sim/             # Agent-based steering (Phase 3)
│   └── tools/           # CLI
├── params/              # 11 TOML parameter files
├── tools/               # Python validation tools
├── tests/               # Test suites
├── docs/                # Documentation
│   ├── generated/       # Auto-generated from TOML
│   ├── manual/          # Manuals and guides
│   └── CHANGE_CONTROL.md # Parameter governance
├── SESSION_STATE/       # AI session persistence
├── CMakeLists.txt       # Build system
└── README.md            # This file
```

## Parameter System

All physics parameters are in `params/*.toml` with provenance tags:

- `[P1]` = Primary source in hand (full compliance)
- `[P2]` = Secondary sources, pending primary verification
- `[P3]` = Engineering judgment (barred from compliance output)
- `[P2-pending]` = Extraction required before compliance use

### Parameter Files

| File | Purpose | Provenance | Phase |
|------|---------|------------|-------|
| `sfpe.toml` | SFPE hydraulic model | All P1 | ✅ Ready |
| `weidmann.toml` | Density-speed relation | All P1 | ✅ Ready |
| `profiles.toml` | Occupant profiles | Mostly P2 | ⚠️ Phase 2 |
| `premovement.toml` | Pre-evacuation timing | Mostly P2 | ⚠️ Phase 2 |
| `sleeping.toml` | Sleeping arousal model | Mostly P2 | ⚠️ Phase 2 |
| `notification.toml` | Notification delays | P1/P2 | ✅ Ready |
| `orca.toml` | ORCA collision avoidance | All P3 | ⚠️ Phase 3 |
| `contact.toml` | Contact force model | All P3 | ⚠️ Phase 3 |
| `impatience.toml` | Impatience mechanism | All P3 | ⚠️ Phase 3 |
| `codes.toml` | Building codes | P2-pending | ⚠️ Phase 2 |
| `presets.toml` | Scenario presets | Mixed | ✅ Ready |

### Validation Tools

```bash
# Check provenance tags
python tools/provenance_lint.py params/

# Validate parameters
python tools/param_validate.py params/

# Generate documentation from params
python tools/gentables.py

# Check cross-references
python tools/xref_lint.py
```

## Determinism

EVAC-SIM uses **Philox4x32-10** counter-based RNG for bit-exact reproducibility:

- Per-agent streams: `(key = seed XOR agent_id, counter = draw_index)`
- Agent i's sequence is independent of iteration order, thread count, and every other agent
- CPU = bit-exact; GPU = statistically verified

See [src/core/include/core/philox.hpp](src/core/include/core/philox.hpp) for implementation.

## Testing

### Test Suites

- **determinism/**: Philox RNG verification
- **unit/**: Core type and parameter tests
- **golden/**: SFPE Handbook worked examples
- **analytic/**: Mathematical property verification
- **rimea/**: European RiMEA 4.0 validation
- **property/**: Invariant-based tests

### Run All Tests

```bash
cmake -B build -S . -DEVACSIM_BUILD_TESTS=ON
cmake --build build
ctest --output-on-failure
```

## Documentation

| Document | Description |
|----------|-------------|
| [SPEC.md](../SPEC.md) | Full specification document |
| [CHANGE_CONTROL.md](docs/CHANGE_CONTROL.md) | Parameter change governance |
| [docs/generated/](docs/generated/) | Auto-generated parameter documentation |
| [docs/smoke_test.md](docs/smoke_test.md) | Quick start guide |

## Contributing

See [SPEC.md](../SPEC.md) for the full specification and [CHANGE_CONTROL.md](docs/CHANGE_CONTROL.md) for parameter change procedures.

## License

See [LICENSE](LICENSE).

---

## Development Timeline

| Phase | Status | Target | Description |
|-------|--------|--------|-------------|
| Phase 0 | ✅ Complete | Week 0 | Foundations |
| Phase 1 | 📋 Ready | Weeks 0-8 | Core Engine |
| Phase 2 | 📋 Planned | Weeks 8-18 | Hydraulic Mode |
| Phase 3 | 📋 Planned | Weeks 18-36 | Steering Mode |
| Phase 4 | 📋 Planned | Weeks 36-52 | Validation |
| Buffer | 📋 Planned | Weeks 52-56 | Contingency |
