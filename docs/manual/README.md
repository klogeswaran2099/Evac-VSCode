# EVAC-SIM Manual Documentation

This directory contains manual documentation for the EVAC-SIM project.

## Documentation Index

| Document | Description |
|----------|-------------|
| [ARCHITECTURE.md](ARCHITECTURE.md) | System architecture and design decisions |
| [BUILDING.md](BUILDING.md) | Building model design (Phase 2) |
| [DETERMINISM.md](DETERMINISM.md) | Determinism architecture and Philox RNG |
| [SMOKE_TEST.md](SMOKE_TEST.md) | Quick start and validation guide |
| [API_REFERENCE.md](API_REFERENCE.md) | API reference for core modules |
| [CONTRIBUTING.md](../CONTRIBUTING.md) | Contribution guidelines |

## Quick Links

- [SPEC.md](../SPEC.md) - Full specification document
- [CHANGE_CONTROL.md](../CHANGE_CONTROL.md) - Parameter change governance
- [Generated docs](../generated/) - Auto-generated from TOML parameters

---

## Phase 0 Documentation Status

| Document | Status | Notes |
|----------|--------|-------|
| ARCHITECTURE.md | ✅ Complete | System design |
| BUILDING.md | 📋 Pending | Phase 2 |
| DETERMINISM.md | ✅ Complete | Philox RNG |
| SMOKE_TEST.md | ✅ Complete | Quick start |
| API_REFERENCE.md | ✅ Basic | Core modules |

---

## Updating Documentation

Documentation is generated from multiple sources:

1. **TOML Parameters** → `tools/gentables.py` → `../generated/`
2. **Source Code** → `doxygen` → API documentation
3. **Manual** → Hand-written → `../manual/`

After changing parameters, regenerate docs:

```bash
cd evacsim
python tools/gentables.py
```

---

*Last updated: 2026-08-29 (Phase 0 completion)*
