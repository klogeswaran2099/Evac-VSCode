# EVAC-SIM: Building Evacuation Simulator

**Version:** 1.0.0 | **Status:** Phase 0 - Foundations

A high-performance crowd evacuation simulator for performance-based life-safety analysis, featuring two coupled engines:

- **Hydraulic Mode**: SFPE network-flow implementation (Gwynne & Rosenbaum 2016 lineage)
- **Steering Mode**: Agent-based ORCA simulation for realistic RSET estimation

## Current Status: Phase 0 - Foundations

Phase 0 is the foundation phase (weeks 1-2). See [SPEC.md](../SPEC.md) §16 for the full implementation plan.

### Phase 0 Exit Gates

- [ ] Spec frozen (SPEC.md v1.2 committed)
- [ ] Provenance applied (all TOML files have provenance tags)
- [ ] xref lint clean (xref_lint.py must pass)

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
│   ├── core/           # Core infrastructure
│   │   ├── include/core/  # Headers (types, errors, logging, config, params, philox)
│   │   └── src/          # Implementations
│   ├── building/        # Building model (Phase 2)
│   ├── hydraulic/       # SFPE hydraulic engine (Phase 2)
│   ├── sim/             # Agent-based steering (Phase 3)
│   └── tools/           # CLI
├── params/              # 11 TOML parameter files
├── tools/               # Python validation tools
├── tests/               # Test suites
├── docs/                # Documentation
└── CMakeLists.txt       # Build system
```

## Parameter System

All physics parameters are in `params/*.toml` with provenance tags:

- `[P1]` = Primary source in hand
- `[P2]` = Secondary sources, pending primary verification
- `[P3]` = Engineering judgment (barred from compliance output)

### Parameter Files

| File | Purpose | Provenance |
|------|---------|------------|
| `sfpe.toml` | SFPE hydraulic model | All P1 |
| `weidmann.toml` | Density-speed relation | All P1 |
| `profiles.toml` | Occupant profiles | Mostly P2 |
| `premovement.toml` | Pre-evacuation timing | Mostly P2 |
| `sleeping.toml` | Sleeping arousal model | Mostly P2 |
| `notification.toml` | Notification delays | P1/P2 |
| `orca.toml` | ORCA collision avoidance | All P3 |
| `contact.toml` | Contact force model | All P3 |
| `impatience.toml` | Impatience mechanism | All P3 |
| `codes.toml` | Building codes | P2-pending |
| `presets.toml` | Scenario presets | Mixed |

### Validation Tools

```bash
# Check provenance tags
python tools/provenance_lint.py params/

# Validate parameters
python tools/param_validate.py params/

# Generate documentation from params
python tools/gentables.py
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

## Contributing

See [SPEC.md](../SPEC.md) for the full specification and [CHANGE_CONTROL.md](docs/CHANGE_CONTROL.md) for parameter change procedures.

## License

See [LICENSE](LICENSE).
