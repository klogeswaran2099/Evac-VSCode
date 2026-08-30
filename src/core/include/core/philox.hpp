// =============================================================================
// EVAC-SIM: Philox4x32-10 Counter-Based Random Number Generator
// =============================================================================
//
// Implementation of Philox4x32-10 as specified in:
//   Salmon, J.K., Moraes, M.A., Dror, R.O., Shaw, D.E. (2011).
//   "Parallel Random Numbers: As Easy as 1, 2, 3." SC11 (Best Paper).
//   DE Shaw Research. Free: random123.scipy.org
//
// DESIGN PROPERTIES (why this RNG, from Day 1):
//   - Counter-based: the Nth random number = f(key, counter). No state
//     to save/restore; trivially parallelizable; perfectly reproducible.
//   - Per-agent streams: agent i's draws derive from
//     (key = seed XOR agent_id, counter = draw_index). Agent i's sequence
//     is INDEPENDENT of iteration order, thread count, and every other
//     agent. This is THE determinism primitive.
//   - Passes BigCrush (TestU01); faster than cuRAND on GPU.
//   - 2^64+ independent streams, period 2^128+.
//   - Philox was designed specifically for GPU parallel computation.
//
// DETERMINISM ROLE:
//   Every stochastic decision in the simulation flows through Philox with
//   recorded (key, counter) pairs. A run can be replayed from the manifest
//   alone. The audit trail records the seed; each agent's stream is
//   derivable; each draw is reproducible.
//
// GPU COMPATIBILITY:
//   Philox is the standard counter-based RNG for CUDA (cuRAND's Philox
//   backend, PyTorch's GPU RNG). The per-agent (key, counter) design maps
//   directly to CUDA thread indices. When Phase 7 ports to GPU, the same
//   RNG produces the same streams.
//
// NUMERICAL DETERMINISM:
//   All arithmetic is integer (uint32_t multiply and XOR). No floating-
//   point involved in the RNG core. Integer ops are exactly reproducible
//   across all platforms and compilers. The float conversion uses a
//   single multiply by 2^-53, which is exact in IEEE 754.
//
// =============================================================================

#ifdef _WIN32
    #define _USE_MATH_DEFINES  // For M_PI on Windows
#endif

#pragma once

#include <array>
#include <cstdint>
#include <cmath>

#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif

namespace evacsim {
namespace determinism {

class Philox4x32 {
public:
    // =====================================================================
    // Type aliases
    // =====================================================================

    using key_type     = std::array<uint32_t, 2>;   // 64-bit key
    using counter_type = std::array<uint32_t, 4>;   // 128-bit counter
    using result_type  = uint32_t;

    // =====================================================================
    // Constructors
    // =====================================================================

    // Basic stream: key derived from seed, counter starts at 0
    explicit Philox4x32(uint64_t seed) {
        key_[0] = static_cast<uint32_t>(seed >> 32);
        key_[1] = static_cast<uint32_t>(seed & 0xFFFFFFFFULL);
        counter_ = {0, 0, 0, 0};
    }

    // Per-agent stream: key = seed XOR (agent_id in both halves)
    // This ensures that agent 0, agent 1, agent 2, ... all get
    // INDEPENDENT streams from the same seed, regardless of the
    // order in which they are processed.
    Philox4x32(uint64_t seed, uint32_t agent_id) {
        // Mix the agent_id into both halves of the key so that
        // consecutive agent IDs produce well-separated streams.
        uint64_t keyed = seed
                       ^ (static_cast<uint64_t>(agent_id) << 32)
                       ^ static_cast<uint64_t>(agent_id);
        key_[0] = static_cast<uint32_t>(keyed >> 32);
        key_[1] = static_cast<uint32_t>(keyed & 0xFFFFFFFFULL);
        counter_ = {0, 0, 0, 0};
    }

    // =====================================================================
    // Core generation
    // =====================================================================

    // Generate 4 uint32_t values (one Philox call)
    counter_type operator()() {
        counter_type result = philox_10_round(counter_, key_);
        bump_counter();
        return result;
    }

    // Generate single uint32_t
    uint32_t operator()(uint32_t) {
        return (*this)()[0];
    }

    // =====================================================================
    // Uniform random numbers [0, 1)
    // =====================================================================

    // IEEE 754 double precision: multiply by 2^-53
    // This is EXACT: 2^-53 has an exact binary representation
    double uniform() {
        // Get 53 bits of randomness
        counter_type block = (*this)();
        uint64_t bits = (static_cast<uint64_t>(block[0]) << 21)
                      | (static_cast<uint64_t>(block[1]) >> 11);
        // Convert to [0, 1) double
        return static_cast<double>(bits) * (1.0 / 9007199254740992.0);  // 2^-53
    }

    // Single-precision [0, 1)
    float uniformf() {
        // Get 24 bits of randomness
        uint32_t bits = (*this)()[0] >> 8;
        // Convert to [0, 1) float (23-bit mantissa)
        union { uint32_t i; float f; } conv;
        conv.i = 0x3F800000 | (bits & 0x7FFFFF);
        return conv.f - 1.0f;  // Result in [0, 1)
    }

    // =====================================================================
    // Normal distribution (Box-Muller, using Philox for both U1 and U2)
    // =====================================================================

    double normal() {
        if (have_cached_normal_) {
            have_cached_normal_ = false;
            return cached_normal_;
        }

        // Box-Muller transform
        double u1 = uniform();
        double u2 = uniform();

        // Avoid log(0)
        while (u1 == 0.0) u1 = uniform();

        double mag = std::sqrt(-2.0 * std::log(u1));
        cached_normal_ = mag * std::cos(2.0 * 3.14159265358979323846 * u2);
        have_cached_normal_ = true;

        return mag * std::sin(2.0 * 3.14159265358979323846 * u2);
    }

    // Mean and standard deviation
    double normal(double mean, double stddev) {
        return mean + stddev * normal();
    }

    float normalf() {
        return static_cast<float>(normal());
    }

    float normalf(float mean, float stddev) {
        return mean + stddev * normalf();
    }

    // =====================================================================
    // Integer ranges
    // =====================================================================

    // Uniform integer in [0, range-1]
    // range must be > 0
    uint32_t range(uint32_t range) {
        if (range == 0) return 0;

        // Rejection sampling for unbiased results
        uint32_t limit = 0xFFFFFFFFU - (0xFFFFFFFFU % range);
        uint32_t value;
        do {
            value = (*this)()[0];
        } while (value >= limit);
        return value % range;
    }

    // Bernoulli trial with probability p
    bool bernoulli(double p) {
        return uniform() < p;
    }

    // =====================================================================
    // Audit / Replay support
    // =====================================================================

    const counter_type& counter() const { return counter_; }
    const key_type&     key()     const { return key_; }

    // Advance counter to a specific position (replay support)
    void set_counter(const counter_type& c) {
        counter_ = c;
    }

    void set_key(const key_type& k) {
        key_ = k;
    }

    // =====================================================================
    // C++ Uniform Random Bit Generator concept
    // =====================================================================

    static constexpr result_type min() { return 0; }
    static constexpr result_type max() { return 0xFFFFFFFF; }

private:
    key_type     key_;
    counter_type counter_;

    bool have_cached_normal_;
    double cached_normal_;

    // Increment the 128-bit counter (little-endian word order)
    void bump_counter() {
        for (int i = 0; i < 4; ++i) {
            if (++counter_[i] != 0) break;
        }
    }

    // =====================================================================
    // Philox core (integer arithmetic — exactly reproducible)
    // =====================================================================

    // Constants from Salmon et al. 2011 (Random123)
    static constexpr uint32_t PHILOX_M4x32_0 = 0xD2511F53;
    static constexpr uint32_t PHILOX_M4x32_1 = 0xCD9E8D57;
    static constexpr uint32_t PHILOX_W4x32_0 = 0x9E3779B9;  // golden ratio
    static constexpr uint32_t PHILOX_W4x32_1 = 0xBB67AE85;  // sqrt(3)-ish

    // Multiply 32x32 -> 64 bits, returning high and low words
    static void mulhilo32(uint32_t a, uint32_t b,
                          uint32_t& hi, uint32_t& lo) {
        uint64_t product = static_cast<uint64_t>(a) * b;
        hi = static_cast<uint32_t>(product >> 32);
        lo = static_cast<uint32_t>(product);
    }

    // Single Philox round
    static counter_type philox_round(const counter_type& ctr,
                                     const key_type& key) {
        uint32_t hi0, lo0, hi1, lo1;
        mulhilo32(PHILOX_M4x32_0, ctr[0], hi0, lo0);
        mulhilo32(PHILOX_M4x32_1, ctr[2], hi1, lo1);

        counter_type output;
        output[0] = hi1 ^ ctr[1] ^ key[0];
        output[1] = lo1;
        output[2] = hi0 ^ ctr[3] ^ key[1];
        output[3] = lo0;
        return output;
    }

    // Full 10-round Philox4x32-10
    static counter_type philox_10_round(const counter_type& ctr,
                                        const key_type& key) {
        counter_type state = ctr;
        key_type k = key;

        for (int round = 0; round < 9; ++round) {
            state = philox_round(state, k);
            k[0] += PHILOX_W4x32_0;
            k[1] += PHILOX_W4x32_1;
        }

        return philox_round(state, k);
    }
};

// =====================================================================
// Global RNG access (for Phase 1 convenience)
// =====================================================================

// Initialize the global RNG with a seed
void initialize_global_rng(uint64_t seed);

// Get the global RNG instance
Philox4x32& get_global_rng();

// Check if global RNG is initialized
bool is_global_rng_initialized();

// =====================================================================
// Convenience distributions
// =====================================================================

// Generate uniform float in [0, 1)
inline float uniform_float() {
    return get_global_rng().uniformf();
}

// Generate uniform double in [0, 1)
inline double uniform_double() {
    return get_global_rng().uniform();
}

// Generate uniform integer in [0, n)
inline uint32_t uniform_int(uint32_t n) {
    return get_global_rng().range(n);
}

// Generate normal distributed float
inline float normal_float(float mean = 0.0f, float stddev = 1.0f) {
    return get_global_rng().normalf(mean, stddev);
}

// Bernoulli trial
inline bool bernoulli(double probability) {
    return get_global_rng().bernoulli(probability);
}

}  // namespace determinism
}  // namespace evacsim
