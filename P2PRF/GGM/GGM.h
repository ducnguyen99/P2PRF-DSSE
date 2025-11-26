#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include <string>

/**
 * GGM PRF building blocks (PRG Split + leaf extract).
 * PRG: AES-128-CTR(seed, counter=0..1) -> 32 bytes; split into two 16B child seeds.
 * Out(): hash leaf seed to fixed-length output.
 */

namespace ggm {

constexpr size_t SEED_LEN = 16;   // 128-bit seed
constexpr size_t OUT_LEN  = 16;   // 128-bit PRF output (adjust as needed)

using Seed   = std::array<uint8_t, SEED_LEN>;
using Output = std::array<uint8_t, OUT_LEN>;

// Expand one seed into two child seeds (left, right).
// Deterministic: AES-CTR with counter 0 and 1.
bool Split(const Seed& parent, Seed& left, Seed& right);

// Map the final leaf seed to an output. Default: H = AES-ECB with fixed key.
Output Out(const Seed& leaf);

// Utility: derive child seed by walking one bit (0=left, 1=right) in-place.
bool Next(const Seed& cur, uint8_t bit, Seed& nxt);

// Convenience: interpret an integer x (0..N-1) as an n-bit string.
std::vector<uint8_t> BitsFromIndex(uint64_t x, uint32_t n);

} // namespace ggm