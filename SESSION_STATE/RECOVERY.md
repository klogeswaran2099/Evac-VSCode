# EVAC-SIM Recovery Guide

**Last Updated:** 2026-08-30 08:00:00+05:30
**Version:** 1.0.0
**Purpose:** Comprehensive guide for recovering session state after context compaction or session loss

---

## Quick Recovery (30 seconds)

If you just need to resume work quickly:

```powershell
# 1. Read current session state
Get-Content "evacsim/SESSION_STATE/CURRENT_SESSION.md"

# 2. Check git status
cd evacsim; git status; git log --oneline -3

# 3. Continue from TASK_QUEUE.md
Get-Content "evacsim/SESSION_STATE/TASK_QUEUE.md"
```

---

## Full Recovery (5 minutes)

### Step 1: Verify Project State

```powershell
# Navigate to project
cd "c:/Users/Logeswaran/Documents/New folder (2)/evacsim"

# Check git status (should be clean)
git status

# Check recent commits
git log --oneline -5

# Verify all directories exist
dir src/core/include/core/
dir src/building/include/building/
dir src/sim/include/sim/
dir params/
dir tools/
```

**Expected output:**
```
On branch master
nothing to commit, working tree clean

90df89b Phase 1: Determinism tests, Replay implementation, FR-24 CI
0c1406d Phase 1 Week 1-2: Spatial indexing, Agent, Replay, FR-24 lint
ee1e1de Phase 1 Week 1: Building model
```

### Step 2: Verify Tools Work

```powershell
# Verify provenance lint
python tools/provenance_lint.py params/

# Verify xref lint
python tools/xref_lint.py

# Verify FR-24 lint
python tools/fr24_lint.py src/

# Verify gentables
python tools/gentables.py --check
```

**Expected output:**
```
Provenance errors: 0
Cross-reference errors: 0
FR-24 errors: 0
```

### Step 3: Verify Build Configuration

```powershell
# Clean build directory (if exists)
Remove-Item -Recurse build -Force -ErrorAction SilentlyContinue

# Configure CMake
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Check CMake output
Get-Content build/CMakeCache.txt | Select-String "CMAKE_CXX_COMPILER"
```

### Step 4: Read Session State

Read these files in order:

1. **CURRENT_SESSION.md** - What was being worked on
2. **TASK_QUEUE.md** - Current task and next steps
3. **PROJECT_CONTEXT.md** - Architecture and design decisions
4. **RECOVERY.md** - This file

### Step 5: Resume Work

Check TASK_QUEUE.md for the next task to work on.

---

## Context Compaction Recovery

### What Happened

The AI context window has a limit. When it fills up, older messages are compacted to make room. This removes detailed context but preserves important facts.

### What Was Preserved

After compaction, the following facts are preserved:
- Project name: EVAC-SIM
- Phase: Phase 1 in progress
- Current task: Week 1-2 complete
- Key file locations
- Recent decisions

### What Was Lost (Needs Restoration)

- Detailed conversation history
- Specific implementation details discussed
- Intermediate states during development

### How to Restore Context

1. **Read SESSION_STATE files** - These contain all preserved state
2. **Check git log** - Commits show what was done
3. **Read SPEC.md** - Refresh specification knowledge
4. **Check code** - Read key files to restore implementation context

---

## File Locations Reference

### Project Root
```
c:/Users/Logeswaran/Documents/New folder (2)/evacsim/
```

### Source Files
```
evacsim/src/core/include/core/
    ├── types.hpp       # Vec2, Timeline, Result<T>
    ├── errors.hpp      # ErrorCode, EvacsimError
    ├── logging.hpp     # Logger interface
    ├── config.hpp     # Configuration
    ├── params.hpp      # All parameters
    └── philox.hpp      # Philox4x32-10 RNG

evacsim/src/building/include/building/
    ├── geometry.hpp    # Point, Line, Polygon, Circle
    ├── floor.hpp      # Floor, Room, Door, Stairwell
    ├── building.hpp    # Building container
    ├── schema.hpp      # JSON validation
    ├── navgraph.hpp    # Navigation graph
    └── reachability.hpp # Reachability analysis

evacsim/src/sim/include/sim/
    ├── agent.hpp       # Agent state machine
    ├── spatial_index.hpp # UniformGrid
    └── replay.hpp      # Replay system (FR-20)
```

### Parameters
```
evacsim/params/
    ├── sfpe.toml          # SFPE model [P1]
    ├── weidmann.toml      # Density-speed [P1]
    ├── profiles.toml      # Occupant profiles [P2]
    ├── premovement.toml   # Response times [P2]
    ├── sleeping.toml      # Arousal model [P2]
    ├── notification.toml  # Delays [P1/P2]
    ├── orca.toml        # ORCA params [P3]
    ├── contact.toml       # Contact model [P3]
    ├── impatience.toml    # Impatience [P3]
    ├── codes.toml         # Building codes [P2-pending]
    └── presets.toml       # Scenarios [Mixed]
```

### Validation Tools
```
evacsim/tools/
    ├── gentables.py          # Generate spec tables
    ├── provenance_lint.py     # Parameter provenance
    ├── param_validate.py     # TOML validation
    ├── xref_lint.py         # Cross-reference validation
    └── fr24_lint.py          # Physics constant lint (NEW)
```

### Session State
```
evacsim/SESSION_STATE/
    ├── CURRENT_SESSION.md   # Current work
    ├── TASK_QUEUE.md        # Task list
    ├── PROJECT_CONTEXT.md   # Architecture
    └── RECOVERY.md         # This file
```

---

## Phase 1 Exit Gate Verification

Before proceeding with Phase 1, verify:

### FR-20: Bit-exact replay
```powershell
# Verify replay system exists
Test-Path "evacsim/src/sim/include/sim/replay.hpp"
Test-Path "evacsim/tests/determinism/test_replay.cpp"
```

### FR-24: Zero hardcoded physics
```powershell
cd evacsim
python tools/fr24_lint.py src/
```
**Expected:** `Total errors: 0`

---

## PowerShell Commands Reference

### Git Commands

```powershell
# Check status
git status

# View recent commits
git log --oneline -5

# View diff of last commit
git show --stat HEAD

# Stage and commit
git add -A
git commit -m "Message"
```

### Build Commands

```powershell
# Configure CMake
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --parallel

# Run tests
ctest --test-dir build --output-on-failure

# Clean build
Remove-Item -Recurse build -Force
```

### Tool Commands

```powershell
# Run provenance lint
python tools/provenance_lint.py params/

# Run xref lint
python tools/xref_lint.py

# Run FR-24 lint
python tools/fr24_lint.py src/

# Run gentables
python tools/gentables.py
```

---

## Next Task Reference

### Phase 1 Week 3 Tasks (Next to Work On)

1. **Create BuildingLoader** - JSON deserialization
2. **Create SchemaValidator** - JSON schema validation
3. **Create example building JSON files**
4. **Integration tests with sample buildings**

**Reference:** TASK_QUEUE.md Section "Phase 1 Week 3"

---

## Emergency Quick Reference

### Documentation
- SPEC.md: `../SPEC.md` (in parent directory)
- API Reference: `docs/manual/API_REFERENCE.md`
- Architecture: `docs/manual/ARCHITECTURE.md`

### Key Files
- Core headers: `src/core/include/core/`
- Building headers: `src/building/include/building/`
- Sim headers: `src/sim/include/sim/`
- CMakeLists.txt: Root directory
- Parameters: `params/*.toml`

### Tools
- gentables.py: Generate docs from TOML
- provenance_lint.py: Check parameter tags
- xref_lint.py: Check cross-references
- fr24_lint.py: Check physics constants (NEW)

---

## Phase 1 Status

### Exit Gate Status
| Requirement | Status | Evidence |
|-------------|--------|----------|
| FR-20: Bit-exact replay | ✅ DONE | Philox ✅, Replay ✅, CI ✅ |
| FR-24: Zero hardcoded physics | ✅ DONE | params.hpp ✅, Lint ✅, CI ✅ |

### Week Progress
| Week | Status | Tasks |
|------|--------|-------|
| Week 1 | ✅ Complete | Building model |
| Week 2 | ✅ Complete | Spatial, Agent, Replay, FR-24 |
| Week 3 | 🔲 Next | Building JSON loader |
| Week 4 | 🔲 Planned | Integration tests |

---

## Checklist for Next Session

```
EVAC-SIM Phase 1 Week 3 Start Checklist
=====================================

1. Read session state files
   [ ] CURRENT_SESSION.md
   [ ] TASK_QUEUE.md
   [ ] PROJECT_CONTEXT.md
   [ ] RECOVERY.md (this file)

2. Verify project state
   [ ] git status (should be clean)
   [ ] git log --oneline -3
   [ ] All directories exist

3. Verify Phase 1 exit gates
   [ ] FR-20: Replay system works
   [ ] FR-24: fr24_lint.py passes

4. Verify build
   [ ] CMake configures
   [ ] cmake --build works

5. Start Phase 1 Week 3
   [ ] Read SPEC.md §10 (Building Model)
   [ ] Create BuildingLoader
   [ ] Create SchemaValidator
   [ ] Create example buildings

6. End of session
   [ ] Update SESSION_STATE files
   [ ] git add -A
   [ ] git commit -m "Phase 1 Week 3: [description]"
```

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
| File | SESSION_STATE/RECOVERY.md |
| Version | 1.0.0 |
| Created | 2026-08-29 |
| Last Updated | 2026-08-30 08:00:00+05:30 |
| Purpose | Session recovery guide |

---

*This file is a recovery guide for AI sessions.*
*Read this file first if context has been compacted.*
