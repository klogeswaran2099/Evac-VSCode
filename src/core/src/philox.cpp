// =============================================================================
// EVAC-SIM: Philox RNG Implementation
// =============================================================================

#include "core/philox.hpp"
#include <cstring>

namespace evacsim {
namespace determinism {

// Global RNG instance
static Philox4x32* g_global_rng = nullptr;
static uint64_t g_global_seed = 0;

void initialize_global_rng(uint64_t seed) {
    if (g_global_rng) {
        delete g_global_rng;
    }
    g_global_rng = new Philox4x32(seed);
    g_global_seed = seed;
}

Philox4x32& get_global_rng() {
    if (!g_global_rng) {
        initialize_global_rng(0x123456789ABCDEF0ULL);  // Default seed
    }
    return *g_global_rng;
}

bool is_global_rng_initialized() {
    return g_global_rng != nullptr;
}

}  // namespace determinism
}  // namespace evacsim
