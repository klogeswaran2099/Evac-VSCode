# Recovery Guide

**Last Updated:** August 29, 2026

## If Context Compacts

### Step 1: Read Session State

```powershell
# Read session state files
Get-Content "evacsim/SESSION_STATE/CURRENT_SESSION.md"
Get-Content "evacsim/SESSION_STATE/TASK_QUEUE.md"
Get-Content "evacsim/SESSION_STATE/PROJECT_CONTEXT.md"
```

### Step 2: Check Git Status

```powershell
# Check git status
cd evacsim
git status
git log --oneline -5
```

### Step 3: Verify Tools

```powershell
# Verify tools work
python evacsim/tools/provenance_lint.py evacsim/params/
python evacsim/tools/xref_lint.py evacsim/SPEC.md
python evacsim/tools/gentables.py --check
```

### Step 4: Resume Work

1. Read TASK_QUEUE.md for current task
2. Continue from where left off
3. Update SESSION_STATE files after changes

## If Build Fails

### CMake Configuration

```powershell
# Clean and reconfigure
Remove-Item -Recurse evacsim/build -Force -ErrorAction SilentlyContinue
cmake -B evacsim/build -S evacsim -DCMAKE_BUILD_TYPE=Release
```

### Build Compilation

```powershell
# Build
cmake --build evacsim/build --parallel

# Run tests
ctest --test-dir evacsim/build --output-on-failure
```

## File Locations

| File | Purpose |
|------|---------|
| `evacsim/SPEC.md` | Full specification |
| `evacsim/params/*.toml` | Physics parameters |
| `evacsim/src/` | Source code |
| `evacsim/tests/` | Test suites |
| `evacsim/docs/generated/` | Generated docs |

## Quick Reference

### Phase 0 Exit Gates

1. Spec frozen - SPEC.md v1.2
2. Provenance lint - `python tools/provenance_lint.py params/`
3. xref lint - `python tools/xref_lint.py SPEC.md`

### Build Commands

```powershell
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build
```

### Run Tools

```powershell
python tools/provenance_lint.py params/
python tools/xref_lint.py SPEC.md
python tools/gentables.py --check
```
