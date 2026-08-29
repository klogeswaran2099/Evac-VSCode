# EVAC-SIM Determinism Architecture

**Version:** 1.0.0 | **Status:** Phase 0 Complete | **Last Updated:** 2026-08-29

---

## Overview

EVAC-SIM requires bit-exact determinism for:
1. **Replay**: Reproduce any simulation from a seed + manifest
2. **Regression**: Detect changes that affect results
3. **Verification**: Compare implementations (CPU vs GPU)
4. **Monte Carlo**: Run reproducible statistical ensembles

---

## Philox4x32-10 RNG

EVAC-SIM uses the **Philox4x32-10** counter-based RNG (Salmon et al. 2011):

### Properties

| Property | Value |
|----------|-------|
| Algorithm | Philox4x32-10 |
| Word size | 32-bit |
| Rounds | 10 |
| Key size | 64-bit (two 32-bit words) |
| State | Counter (64-bit) + Key (64-bit) |
| Period | 2^66 bytes |
| Statistical quality | Passes BigCrush |
| GPU suitability | Excellent (parallel streams) |

### Why Philox?

Compared to other RNGs:

| RNG | Counter-based | GPU-friendly | BigCrush | Reproducibility |
|-----|---------------|--------------|----------|-----------------|
| Philox4x32-10 | ✅ | ✅ | ✅ | Per-stream |
| ARS (AES-based) | ✅ | ✅ | ✅ | Per-stream |
| WELL512 | ❌ | ❌ | ✅ | Global state |
| MT19937 | ❌ | ❌ | ⚠️ | Global state |
| PCG | ⚠️ | ⚠️ | ✅ | Limited |

**Philox wins** because:
- Counter-based = no state to save/restore
- Per-stream = independent of iteration order
- GPU-friendly = consistent CPU/GPU results

---

## Per-Agent Streams

### Key Derivation

Each agent gets an independent RNG stream:

```
agent_id: uint32_t  (0 to N-1)
global_seed: uint64_t (user-provided)

key = global_seed XOR agent_id
```

### Draw Procedure

Each random draw:

```
counter += 1  // Atomic increment
output = philox(key, counter)
```

### Independence Guarantees

1. **No shared state** - Each agent's counter is independent
2. **No order dependency** - Agent i's sequence doesn't depend on agent j
3. **No thread dependency** - Parallel execution produces same results

---

## Float Distribution

Philox4x32-10 produces 32-bit integers. Converting to floats:

### Uniform [0, 1)

```cpp
// Direct conversion (simple)
float u = (float)philox_output / (float)0xFFFFFFFF;

// Magic constant (Knuth, recommended)
float u = (philox_output >> 8) * (1.0f / 16777216.0f);
```

### Normal Distribution (Box-Muller)

```cpp
// Two uniform draws → one normal draw
float u1 = uniform();
float u2 = uniform();
float normal = sqrt(-2 * log(u1)) * cos(2 * pi * u2);
```

### Exponential Distribution

```cpp
// For evacuation distances
float u = uniform();
float exp_sample = -log(u) * lambda;
```

---

## Replay System

### Manifest Format

```json
{
  "version": "1.0",
  "global_seed": 0x12345678,
  "building": "office_floor.json",
  "timesteps": 3600,
  "dt": 0.5,
  "results_hash": "sha256:..."
}
```

### Replay Procedure

```
1. Load manifest (JSON)
2. Parse building model
3. Initialize Philox with global_seed
4. For each agent i:
     Set key = global_seed XOR i
     Set counter = 0
5. Simulate (deterministic)
6. Verify results_hash matches
```

### Hash Verification

After each simulation, compute:

```cpp
sha256(global_seed + building_hash + timesteps + trajectory_data)
```

Store in manifest. On replay, verify hash matches.

---

## Determinism Flags

On x86/x64, IEEE 754 compliance is NOT guaranteed by default.

### Required Compiler Flags

| Compiler | Flags |
|----------|-------|
| GCC | `-fno-fast-math -ffp-contract=off -fno-associative-math` |
| Clang | `-fno-fast-math -ffp-contract=off -fno-associative-math` |
| MSVC | `/fp:strict /fp:except` |

### EVAC-SIM CMake Flags

```cmake
# Determinism flags (CMakeLists.txt)
add_compile_options(
  -fno-fast-math
  -ffp-contract=off
  -fno-associative-math
)

# Or for MSVC:
# add_compile_options(/fp:strict)
```

### Runtime Verification

```cpp
// Verify float behavior
static_assert(sizeof(float) == 4);
static_assert(std::numeric_limits<float>::is_iec559);

// Check denormals are flushed
assert(FLT_MIN / 2.0f == 0.0f);

// Verify associativity is NOT assumed
float a = 1e10f, b = -1e10f, c = 1.0f;
assert((a + b) + c != a + (b + c));  // Should be true!
```

---

## Monte Carlo Support

### Ensemble Simulation

```cpp
for (int run = 0; run < N_RUNS; run++) {
  uint64_t seed = base_seed + run;
  auto result = simulate(building, seed);
  collect_statistics(result);
}
```

### Statistical Analysis

| Metric | Method |
|--------|--------|
| Mean RSET | Sample mean |
| Std dev | Sample std dev |
| Confidence interval | t-distribution |
| Percentiles | Order statistics |
| P(RSET < ASET) | Monte Carlo |

### Parallel Execution

```cpp
// Each thread gets independent seed stream
#pragma omp parallel for
for (int run = 0; run < N_RUNS; run++) {
  uint64_t seed = base_seed + run * 1000;
  simulate(building, seed);
}
```

Results are identical regardless of thread scheduling because:
- Agent RNG streams are independent
- No shared state between agents
- Reductions use associativity (safe for max, min, etc.)

---

## Testing

### Determinism Test Suite

```
tests/determinism/
├── test_philox_validation.cpp    # Validate Philox output
├── test_per_agent_streams.cpp    # Verify stream independence
├── test_replay.cpp               # Round-trip replay
└── test_monte_carlo.cpp          # Parallel MC consistency
```

### Test: Stream Independence

```cpp
TEST_CASE("Agent streams are independent") {
  uint64_t seed = 0x12345678;
  
  // Agent 0 draws 100 numbers
  Philox rng0(seed ^ 0);
  std::vector<uint32_t> seq0;
  for (int i = 0; i < 100; i++) seq0.push_back(rng0());
  
  // Agent 1 draws 100 numbers
  Philox rng1(seed ^ 1);
  std::vector<uint32_t> seq1;
  for (int i = 0; i < 100; i++) seq1.push_back(rng1());
  
  // Sequences must differ
  CHECK(seq0 != seq1);
  
  // But agent 0 again must repeat
  Philox rng0_replay(seed ^ 0);
  for (int i = 0; i < 100; i++) {
    CHECK(rng0_replay() == seq0[i]);
  }
}
```

### Test: Replay

```cpp
TEST_CASE("Replay produces identical results") {
  auto result1 = simulate(building, seed);
  auto result2 = simulate(building, seed);
  
  CHECK(result1.final_time == result2.final_time);
  CHECK(result1.trajectory == result2.trajectory);
  CHECK(result1.hash == result2.hash);
}
```

---

## Floating-Point Considerations

### Addition Order

```cpp
// UNSAFE: Different order = different result
float sum1 = a + b + c;
float sum2 = c + b + a;

// SAFE: Accumulate in fixed order
float sum = 0;
for (auto x : {a, b, c}) sum += x;
```

### Cancellation

```cpp
// Large numbers subtract → lost precision
float bad = 1e10f - 1e10f + 1.0f;  // May be 0.0 or 1.0

// Safe: Reorder operations
float good = 1.0f + (1e10f - 1e10f);  // Always 1.0
```

### NaN/Inf Propagation

```cpp
// Deterministic NaN (from 0/0)
float nan = 0.0f / 0.0f;

// But operations on NaN are deterministic
float result = nan + 1.0f;  // Always NaN
```

---

## References

- Salmon et al. 2011 - "Parallel Random Numbers: As Easy as 1, 2, 3"
- John K. Salmon et al., SC '11 - Philox paper
- SPEC.md v1.2 §12 - Determinism requirements

---

## Implementation

See [src/core/include/core/philox.hpp](../../src/core/include/core/philox.hpp) for the full implementation.

---

*Last updated: 2026-08-29 (Phase 0 completion)*
