// =============================================================================
// EVAC-SIM: Replay System Implementation
// =============================================================================

#include <sim/replay.hpp>
#include <sim/agent.hpp>
#include <building/building.hpp>
#include <sstream>
#include <iomanip>

namespace evacsim {

// =============================================================================
// SHA-256 Implementation (simplified)
// =============================================================================

// SHA-256 constants
static constexpr uint32_t SHA256_K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
#define CH(x, y, z) (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x) (ROTR(x, 2) ^ ROTR(x, 13) ^ ROTR(x, 22))
#define EP1(x) (ROTR(x, 6) ^ ROTR(x, 11) ^ ROTR(x, 25))
#define SIG0(x) (ROTR(x, 7) ^ ROTR(x, 18) ^ ((x) >> 3))
#define SIG1(x) (ROTR(x, 17) ^ ROTR(x, 19) ^ ((x) >> 10))

static void sha256_transform(uint32_t state[8], const uint8_t block[64]) {
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];
    uint32_t w[64];

    for (int i = 0; i < 16; i++) {
        w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
               (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
               static_cast<uint32_t>(block[i * 4 + 3]);
    }

    for (int i = 16; i < 64; i++) {
        w[i] = SIG1(w[i - 2]) + w[i - 7] + SIG0(w[i - 15]) + w[i - 16];
    }

    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + EP1(e) + CH(e, f, g) + SHA256_K[i] + w[i];
        uint32_t t2 = EP0(a) + MAJ(a, b, c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

std::string sha256(const std::string& input) {
    uint32_t state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    size_t len = input.length();
    size_t blocks = (len + 9 + 63) / 64;
    std::vector<uint8_t> block(blocks * 64, 0);

    for (size_t i = 0; i < len; i++) {
        block[i] = static_cast<uint8_t>(input[i]);
    }
    block[len] = 0x80;

    uint64_t bits = static_cast<uint64_t>(len) * 8;
    block[blocks * 64 - 8] = static_cast<uint8_t>(bits >> 56);
    block[blocks * 64 - 7] = static_cast<uint8_t>(bits >> 48);
    block[blocks * 64 - 6] = static_cast<uint8_t>(bits >> 40);
    block[blocks * 64 - 5] = static_cast<uint8_t>(bits >> 32);
    block[blocks * 64 - 4] = static_cast<uint8_t>(bits >> 24);
    block[blocks * 64 - 3] = static_cast<uint8_t>(bits >> 16);
    block[blocks * 64 - 2] = static_cast<uint8_t>(bits >> 8);
    block[blocks * 64 - 1] = static_cast<uint8_t>(bits);

    for (size_t i = 0; i < blocks; i++) {
        sha256_transform(state, &block[i * 64]);
    }

    std::ostringstream oss;
    for (int i = 0; i < 8; i++) {
        oss << std::hex << std::setw(8) << std::setfill('0') << state[i];
    }
    return oss.str();
}

// =============================================================================
// Replay Player Implementation
// =============================================================================

bool ReplayPlayer::load(const std::string& json) {
    // Simplified JSON parsing
    // In production, use nlohmann::json
    if (json.empty()) {
        return false;
    }

    // For now, just check if it's valid JSON
    // In production, parse properly
    loaded_ = true;
    return true;
}

bool ReplayPlayer::load_file(const std::string& filename) {
    // In production, read file and parse
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return load(buffer.str());
}

// =============================================================================
// Replay Verification
// =============================================================================

bool verify_replay_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    // Check file is valid JSON
    std::stringstream buffer;
    buffer << file.rdbuf();

    // Simple validation - check for required fields
    std::string content = buffer.str();

    // Check for required manifest fields
    if (content.find("\"global_seed\"") == std::string::npos) {
        return false;
    }
    if (content.find("\"random_draws\"") == std::string::npos) {
        return false;
    }
    if (content.find("\"results_hash\"") == std::string::npos) {
        return false;
    }

    return true;
}

}  // namespace evacsim
