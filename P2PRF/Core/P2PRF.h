#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace p2prf {

// -----------------------------------------------------------------------------
// Basic types
// -----------------------------------------------------------------------------

// Output length of the PRF (128 bits)
constexpr std::size_t OUT_LEN = 16;

// PRF output type
using PRFOut = std::array<std::uint8_t, OUT_LEN>;

// Small-domain parameters: domain = {0,...,2^n - 1}
struct SmallDomainParams {
    std::uint32_t n;  // log2(domain size)
};

// -----------------------------------------------------------------------------
// PDPF: Private Distributed Point Function (simple, small-domain version)
//
// We secret-share a point function f_alpha : {0..N-1} -> {0,1}^OUT_LEN
// such that:
//   share0(x) XOR share1(x) = value   if x == alpha
//   share0(x) XOR share1(x) = 0       otherwise.
//
// We generate share0(x) as PRF(seed0, x), and define share1(x) = share0(x)
// for x != alpha, and share1(alpha) = share0(alpha) XOR value.
// Each share table alone is pseudorandom (PRF outputs), and alpha is hidden.
// -----------------------------------------------------------------------------

struct PDPFKey {
    SmallDomainParams P;
    std::vector<PRFOut> table;   // table[x] = share(x)
};

// Generate two PDPF keys for point (alpha, value)
void PDPF_Gen(const SmallDomainParams& P,
              std::uint64_t alpha,
              const PRFOut& value,
              PDPFKey& k0,
              PDPFKey& k1);

// Evaluate a PDPF key on x
void PDPF_Eval(const PDPFKey& k, std::uint64_t x, PRFOut& out);

// -----------------------------------------------------------------------------
// P2PRF: Private puncturable PRF (two-key) built from PDPF + HMAC-PRF
//
// Let G(seed, x) = HMAC(seed, x) be a PRF.
// Let (k0, k1) be PDPF shares for (alpha, value).
// Define:
//   Eval0(x) = G(seed, x) XOR share0(x)
//   Eval1(x) = G(seed, x) XOR share1(x)
//
// Then:
//   Eval0(x) XOR Eval1(x) = value if x == alpha, else 0,
// and each side alone is pseudorandom under PRF security of HMAC.
// -----------------------------------------------------------------------------

struct P2PRFKeyPair {
    SmallDomainParams P;
    std::uint64_t alpha;                 // punctured point
    std::array<std::uint8_t, 16> seed;   // HMAC key for G
    PRFOut value;                        // point value at alpha
    PDPFKey k0;                          // PDPF share 0
    PDPFKey k1;                          // PDPF share 1
};

// Generate a P2PRF key pair punctured at alpha
P2PRFKeyPair P2PRF_Gen(const SmallDomainParams& P, std::uint64_t alpha);

// Evaluate "full" key (side 0) at x
void P2PRF_Eval0(const P2PRFKeyPair& kp, std::uint64_t x, PRFOut& out);

// Evaluate "punctured" key (side 1) at x
void P2PRF_Eval1(const P2PRFKeyPair& kp, std::uint64_t x, PRFOut& out);

} // namespace p2prf
