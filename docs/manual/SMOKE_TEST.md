# EVAC-SIM Smoke Test Guide

**Version:** 1.0.0 | **Status:** Phase 0 Complete | **Last Updated:** 2026-08-29

---

## Purpose

This guide provides a quick validation that EVAC-SIM is correctly installed and functioning. Complete this smoke test before running production simulations.

---

## Prerequisites

- [ ] C++17 compiler (GCC 11+, Clang 14+, or MSVC 2019+)
- [ ] CMake 3.24+
- [ ] Python 3.11+
- [ ] Git
- [ ] 2GB disk space

Check versions:

```bash
g++ --version    # Should be 11+ or 14+
cmake --version  # Should be 3.24+
python --version # Should be 3.11+
git --version    # Any recent version
```

---

## Step 1: Clone and Build

```bash
# Clone the repository
git clone <repo-url> evacsim
cd evacsim

# Create build directory
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build (may take 5-10 minutes on first run)
cmake --build build --parallel
```

Expected output:
```
[100%] Built target evacsim
```

---

## Step 2: Run the CLI

```bash
# Check CLI help
./build/bin/evacsim --help
```

Expected output:
```
EVAC-SIM: Building Evacuation Simulator
Usage: evacsim [options]

Options:
  -h, --help              Show this help message
  -v, --version           Show version
  -b, --building <file>   Building JSON file
  -s, --seed <n>          Random seed (default: 0x12345678)
  -m, --mode <mode>       Simulation mode (hydraulic/steering)
  -o, --output <dir>      Output directory
```

---

## Step 3: Validate Parameter Files

```bash
# Run provenance lint
python tools/provenance_lint.py params/

# Run parameter validation
python tools/param_validate.py params/

# Run cross-reference check
python tools/xref_lint.py
```

Expected output (provenance_lint):
```
Checking: params/sfpe.toml
Checking: params/weidmann.toml
...
Total: 11 files
Provenance errors: 0
Provenance warnings: 286 (expected - P2/P3 tags)
```

Expected output (xref_lint):
```
Checking: ../SPEC.md
Checking: docs/generated/*.md
...
Total: 10 files
Cross-reference errors: 0
```

---

## Step 4: Build and Run Tests

```bash
# Configure with tests
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -DEVACSIM_BUILD_TESTS=ON

# Build tests
cmake --build build

# Run determinism tests
./build/tests/determinism/test_philox_validation

# Run unit tests
./build/tests/unit/test_types
```

Expected output:
```
===============================================================================
test suite: evacsim determinism tests
===============================================================================
test cases: 5
tests: 25 passed, 0 failed
===============================================================================
```

---

## Step 5: Generate Documentation

```bash
# Generate parameter tables
python tools/gentables.py

# Check generated docs
ls docs/generated/
```

Expected files:
```
codes_tables.md
notification_tables.md
premovement_tables.md
preset_catalog.md
profile_tables.md
provenance_report.md
quarantine_report.md
sfpe_tables.md
sleeping_tables.md
```

---

## Step 6: Quick Simulation (Phase 2+)

This step requires Phase 2 completion (building model). Skip if in Phase 0/1.

```bash
# Run a simple office floor scenario
./build/bin/evacsim \
  --building examples/office_floor.json \
  --mode hydraulic \
  --seed 0x12345678 \
  --output results/
```

Expected output:
```
EVAC-SIM v1.0.0
Simulation mode: hydraulic
Building: office_floor.json
Seed: 0x12345678

Initializing building...
Loading 150 agents...
Simulation progress: 100%
Final evacuation time: 187.5s
Total flows verified: ✓
```

---

## Troubleshooting

### Build Errors

| Error | Solution |
|-------|----------|
| `Could not find CMake` | Install CMake 3.24+ |
| `C++17 not supported` | Update compiler |
| `FetchContent timeout` | Check internet connection, retry |

### Test Failures

| Test | Possible Cause | Solution |
|------|----------------|----------|
| `philox_validation` | Compiler optimization issue | Use `-DCMAKE_BUILD_TYPE=Release` |
| `determinism_replay` | Non-deterministic platform | Report bug |
| `param_validation` | TOML syntax error | Check params/*.toml |

### Runtime Errors

| Error | Solution |
|-------|----------|
| `Segmentation fault` | Check building JSON syntax |
| `Out of memory` | Reduce agent count |
| `NaN in trajectory` | Check physics parameters |

---

## Validation Checklist

Complete this checklist after running the smoke test:

| Check | Status |
|-------|--------|
| CMake configures without errors | ☐ |
| Build completes successfully | ☐ |
| CLI `--help` works | ☐ |
| `provenance_lint.py` runs (0 errors) | ☐ |
| `xref_lint.py` runs (0 errors) | ☐ |
| Determinism tests pass | ☐ |
| Unit tests pass | ☐ |
| Documentation generates | ☐ |
| Git working tree is clean | ☐ |

---

## Next Steps

After completing the smoke test:

1. **Phase 1** - Core Engine (Weeks 0-8)
   - Building model
   - Spatial indexing
   - Config system

2. **Phase 2** - Hydraulic Mode (Weeks 8-18)
   - SFPE flow calculations
   - Golden vector validation

3. **Phase 3** - Steering Mode (Weeks 18-36)
   - ORCA agent simulation
   - Contact/impatience models

---

## References

- [README.md](../README.md) - Project overview
- [ARCHITECTURE.md](ARCHITECTURE.md) - System architecture
- [DETERMINISM.md](DETERMINISM.md) - Determinism details
- [SPEC.md](../SPEC.md) - Full specification

---

*Last updated: 2026-08-29 (Phase 0 completion)*
