# Project Context

**Last Updated:** August 29, 2026

## Project Overview

**EVAC-SIM** is a building evacuation simulator for performance-based life-safety analysis.

### Two-Mode Architecture

1. **Hydraulic Mode** - SFPE network-flow implementation
2. **Steering Mode** - Agent-based ORCA simulation

### Target Performance

- 10,000+ agents at 60 FPS
- Bit-exact determinism (Philox4x32-10 RNG)
- GPU acceleration (Phase 7)

## Architecture

### Source Structure

```
evacsim/src/
├── core/          # Core infrastructure
│   ├── include/core/  # Headers
│   └── src/          # Implementations
├── building/      # Building model (Phase 2)
├── hydraulic/     # SFPE engine (Phase 2)
├── sim/           # Agent simulation (Phase 3)
└── tools/         # CLI
```

### Key Design Decisions

| Decision | Rationale |
|----------|-----------|
| Philox4x32-10 RNG | Counter-based, GPU-friendly, passes BigCrush |
| TOML parameters | Human-readable, validated schema |
| Catch2 tests | Header-only, modern C++17 |
| CMake FetchContent | No external dependencies |
| SI units only | Avoid imperial confusion |

### Parameter Provenance

| Tag | Meaning | Compliance |
|-----|---------|------------|
| [P1] | Primary source in hand | ✅ Full compliance |
| [P2] | Secondary sources | ⚠️ Pending verification |
| [P3] | Engineering judgment | ❌ Barred from compliance |
| P2-pending | Extraction required | ❌ Blocked |

### Dependencies

| Dependency | Version | Purpose |
|------------|---------|---------|
| tomlplusplus | 3.4.0 | TOML parsing |
| spdlog | 1.14.1 | Logging |
| nlohmann/json | 3.11.3 | JSON building format |
| Catch2 | 3.5.2 | Testing |

## Implementation Notes

### Determinism Architecture

The Philox4x32-10 RNG is the core determinism primitive:
- Per-agent streams: `key = seed XOR agent_id`
- Counter-based: no state to save/restore
- Bit-exact across platforms (with FP flags)
- Replay from manifest alone

### Phase 0 Exit Gates

1. ✅ Spec frozen (SPEC.md v1.2)
2. ✅ Provenance applied (provenance_lint.py: 0 errors)
3. ✅ xref lint clean (xref_lint.py: 0 errors)

### Known Issues

1. **codes.toml** - P2-pending extraction required in Phase 2
2. **ORCA/contact/impatience** - P3 uncalibrated until Phase 3
3. **Generated docs** - Must be regenerated after TOML changes

## References

- SPEC.md v1.2 - Full specification
- SFPE Handbook 5th Ed. Ch. 59, 64 - Primary source
- van den Berg et al. 2011 - ORCA algorithm
- Salmon et al. 2011 - Philox RNG
