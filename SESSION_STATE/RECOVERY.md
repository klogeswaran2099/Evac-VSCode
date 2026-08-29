# EVAC-SIM Recovery Guide

**Last Updated:** 2026-08-29 23:00:00+05:30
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
dir params/
dir tools/
dir tests/
```

**Expected output:**
```
On branch master
nothing to commit, working tree clean

50740aa Initialize project structure and core infrastructure
...
```

### Step 2: Verify Tools Work

```powershell
# Verify provenance lint
python tools/provenance_lint.py params/

# Verify xref lint
python tools/xref_lint.py

# Verify gentables
python tools/gentables.py --check
```

**Expected output:**
```
Provenance errors: 0
Cross-reference errors: 0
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
- Phase: Phase 0 Complete
- Current task: Ready for Phase 1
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
    ├── config.hpp      # Configuration
    ├── params.hpp      # All parameters
    └── philox.hpp      # Philox4x32-10 RNG

evacsim/src/core/src/
    ├── config.cpp
    ├── errors.cpp
    ├── logging.cpp
    ├── params.cpp
    └── philox.cpp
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
    ├── orca.toml         # ORCA params [P3]
    ├── contact.toml       # Contact model [P3]
    ├── impatience.toml    # Impatience [P3]
    ├── codes.toml         # Building codes [P2-pending]
    └── presets.toml       # Scenarios [Mixed]
```

### Documentation
```
evacsim/docs/
    ├── CHANGE_CONTROL.md    # Parameter governance
    ├── generated/           # Auto-generated from TOML
    │   ├── sfpe_tables.md
    │   ├── provenance_report.md
    │   └── ...
    └── manual/              # Hand-written
        ├── ARCHITECTURE.md
        ├── DETERMINISM.md
        ├── SMOKE_TEST.md
        └── API_REFERENCE.md
```

### Session State
```
evacsim/SESSION_STATE/
    ├── CURRENT_SESSION.md   # Current work
    ├── TASK_QUEUE.md        # Task list
    ├── PROJECT_CONTEXT.md   # Architecture
    └── RECOVERY.md          # This file
```

### Specification
```
c:/Users/Logeswaran/Documents/New folder (2)/SPEC.md  # v1.2
c:/Users/Logeswaran/Documents/New folder (2)/PARAMS.txt
```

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

# Create new branch
git checkout -b feature/building-model

# Stage and commit
git add -A
git commit -m "Message"

# Push to remote (if configured)
git push origin master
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

# Run gentables
python tools/gentables.py

# Run param validate
python tools/param_validate.py params/
```

### File Operations

```powershell
# List directory
dir evacsim/src/core/include/core/

# Read file
Get-Content evacsim/README.md

# Search in files
Select-String -Path "evacsim/src/**/*.hpp" -Pattern "class Philox"

# Copy file
Copy-Item source.cpp destination.cpp

# Create directory
New-Item -ItemType Directory -Path evacsim/src/new/
```

---

## Phase 0 Exit Gates (Verification)

Before starting Phase 1, verify Phase 0 is complete:

### Gate 1: Spec Frozen
```powershell
# Verify SPEC.md exists and is v1.2
Get-Content "c:/Users/Logeswaran/Documents/New folder (2)/SPEC.md" | Select-String "Version:.*1.2"
```

### Gate 2: Provenance Applied
```powershell
cd evacsim
python tools/provenance_lint.py params/
```
**Expected:** `Provenance errors: 0`

### Gate 3: xref lint Clean
```powershell
cd evacsim
python tools/xref_lint.py
```
**Expected:** `Cross-reference errors: 0`

---

## Phase 1 Start Checklist

Before starting Phase 1 Week 1 tasks:

- [ ] Phase 0 exit gates verified
- [ ] Git status clean
- [ ] CMake configures without errors
- [ ] Session state files read
- [ ] TASK_QUEUE.md reviewed
- [ ] Next task identified

---

## Common Issues and Solutions

### Issue: CMake Configuration Fails

**Symptom:** CMake configure fails with missing dependencies

**Solution:**
```powershell
# Clear CMake cache
Remove-Item -Recurse build -Force

# Retry configure
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -DCMAKE_VERBOSE_MAKEFILE=ON
```

### Issue: Provenance Lint Errors

**Symptom:** `Provenance errors: N` where N > 0

**Solution:**
```powershell
# Check which files have errors
python tools/provenance_lint.py params/ --verbose

# Fix the tagged parameters
# See CHANGE_CONTROL.md for process
```

### Issue: Git Working Tree Not Clean

**Symptom:** `git status` shows uncommitted changes

**Solution:**
```powershell
# Review changes
git status
git diff --stat

# Either commit or stash
git add -A; git commit -m "WIP: Description"
# OR
git stash
```

### Issue: Tools Not Found

**Symptom:** `python: The term 'python' is not recognized`

**Solution:**
```powershell
# Use python3 instead
python3 tools/provenance_lint.py params/

# Or find python path
where python
where python3
```

### Issue: Build Timeout

**Symptom:** Build takes too long or times out

**Solution:**
```powershell
# Use fewer parallel jobs
cmake --build build --parallel 2

# Or build specific target
cmake --build build --target evacsim --parallel 2
```

### Issue: Session State Files Missing

**Symptom:** SESSION_STATE directory or files missing

**Solution:**
```powershell
# Recreate from git history
git checkout HEAD -- evacsim/SESSION_STATE/

# Or restore from specific commit
git checkout 4b6e351 -- evacsim/SESSION_STATE/
```

---

## Next Task Reference

### Phase 1 Week 1 Tasks (Next to Work On)

1. **Create Building.hpp** - Building container class
2. **Create Floor.hpp** - Floor level representation
3. **Create Room.hpp** - Room geometry
4. **Create Geometry.hpp** - Point, Line, Polygon primitives
5. **Create Building.cpp** - Implementation
6. **Create test_building.cpp** - Unit tests

**Reference:** TASK_QUEUE.md Section "Phase 1 Week 1"

---

## Emergency Contact Information

### Documentation
- SPEC.md: `../SPEC.md` (in parent directory)
- API Reference: `docs/manual/API_REFERENCE.md`
- Architecture: `docs/manual/ARCHITECTURE.md`

### Key Files
- Core headers: `src/core/include/core/`
- CMakeLists.txt: Root directory
- Parameters: `params/*.toml`

### Tools
- gentables.py: Generate docs from TOML
- provenance_lint.py: Check parameter tags
- xref_lint.py: Check cross-references

---

## Session Metadata

| Field | Value |
|-------|-------|
| Project | EVAC-SIM |
| Phase | Phase 0 Complete |
| Last Session | 2026-08-29 23:00:00+05:30 |
| Session Duration | ~23 hours |
| Git Commits | 5 |
| Working Tree | Clean |

---

## Checklist for Next Session

Print or copy this checklist for the next session:

```
EVAC-SIM Phase 1 Start Checklist
================================

1. Read session state files
   [ ] CURRENT_SESSION.md
   [ ] TASK_QUEUE.md
   [ ] PROJECT_CONTEXT.md
   [ ] RECOVERY.md (this file)

2. Verify project state
   [ ] git status (should be clean)
   [ ] git log --oneline -3
   [ ] All directories exist

3. Verify Phase 0 exit gates
   [ ] SPEC.md v1.2 exists
   [ ] provenance_lint.py: 0 errors
   [ ] xref_lint.py: 0 errors

4. Verify build
   [ ] CMake configures
   [ ] cmake --build works

5. Start Phase 1 Week 1
   [ ] Read SPEC.md §10 (Building Model)
   [ ] Create Building.hpp
   [ ] Create Floor.hpp
   [ ] Create Room.hpp
   [ ] Create Geometry.hpp
   [ ] Write unit tests

6. End of session
   [ ] Update SESSION_STATE files
   [ ] git add -A
   [ ] git commit -m "Phase 1: [description]"
```

---

## Change Log

| Date | Version | Changes |
|------|---------|---------|
| 2026-08-29 | 1.0.0 | Initial creation (Phase 0) |

---

## Metadata

| Field | Value |
|-------|-------|
| File | SESSION_STATE/RECOVERY.md |
| Version | 1.0.0 |
| Created | 2026-08-29 |
| Last Updated | 2026-08-29 23:00:00+05:30 |
| Purpose | Session recovery guide |

---

*This file is a recovery guide for AI sessions.*
*Read this file first if context has been compacted.*
