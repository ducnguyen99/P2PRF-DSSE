// #include "P2PRF.h"

// #include <stdexcept>
// #include <cstring>
// #include <openssl/hmac.h>
// #include <openssl/rand.h>

// namespace p2prf {

// // -----------------------------------------------------------------------------
// // Internal: HMAC-based PRF G(seed, x) -> OUT_LEN bytes
// // -----------------------------------------------------------------------------
// static void hmac_prf(const std::uint8_t seed[16],
//                      std::uint64_t x,
//                      PRFOut& out)
// {
//     std::uint8_t x_bytes[8];
//     std::memcpy(x_bytes, &x, sizeof(x));

//     unsigned int len = 0;
//     std::uint8_t full_digest[32]; // SHA256 output

//     HMAC(EVP_sha256(),
//          seed, 16,
//          x_bytes, 8,
//          full_digest, &len);

//     // Take first OUT_LEN bytes
//     std::memcpy(out.data(), full_digest, OUT_LEN);
// }

// // -----------------------------------------------------------------------------
// // PDPF: Simple small-domain construction with PRF-based shares
// //
// // Optimization vs earlier version:
// //   - We no longer call RAND_bytes for each table entry.
// //   - Instead, we fix a random 16-byte seed0 and define
// //       share0[x] = HMAC(seed0, x)
// //     This is much faster and still pseudorandom.
// //   - share1[x] = share0[x] for x != alpha
// //   - share1[alpha] = share0[alpha] XOR value
// // -----------------------------------------------------------------------------

// void PDPF_Gen(const SmallDomainParams& P,
//               std::uint64_t alpha,
//               const PRFOut& value,
//               PDPFKey& k0,
//               PDPFKey& k1)
// {
//     const std::uint64_t N = (std::uint64_t(1) << P.n);
//     if (alpha >= N) {
//         throw std::runtime_error("PDPF_Gen: alpha out of range");
//     }

//     k0.P = P;
//     k1.P = P;
//     k0.table.resize(N);
//     k1.table.resize(N);

//     // Seed for PRF that generates share0(x)
//     std::array<std::uint8_t, 16> seed0;
//     if (RAND_bytes(seed0.data(), 16) != 1) {
//         throw std::runtime_error("RAND_bytes(seed0) failed");
//     }

//     // Fill share0(x) = HMAC(seed0, x)
//     for (std::uint64_t x = 0; x < N; ++x) {
//         hmac_prf(seed0.data(), x, k0.table[x]);
//     }

//     // share1(x) = share0(x) for all x
//     k1.table = k0.table;

//     // At alpha: share1(alpha) = share0(alpha) XOR value
//     for (std::size_t i = 0; i < OUT_LEN; ++i) {
//         k1.table[alpha][i] =
//             static_cast<std::uint8_t>(k0.table[alpha][i] ^ value[i]);
//     }
// }

// void PDPF_Eval(const PDPFKey& k, std::uint64_t x, PRFOut& out)
// {
//     const std::uint64_t N = (std::uint64_t(1) << k.P.n);
//     if (x >= N) {
//         throw std::runtime_error("PDPF_Eval: x out of range");
//     }
//     out = k.table[x];
// }

// // -----------------------------------------------------------------------------
// // P2PRF: Built from PDPF + HMAC-PRF masking
// // -----------------------------------------------------------------------------

// P2PRFKeyPair P2PRF_Gen(const SmallDomainParams& P, std::uint64_t alpha)
// {
//     const std::uint64_t N = (std::uint64_t(1) << P.n);
//     if (alpha >= N) {
//         throw std::runtime_error("P2PRF_Gen: alpha out of range");
//     }

//     P2PRFKeyPair kp;
//     kp.P     = P;
//     kp.alpha = alpha;

//     // 1) Sample HMAC seed for the global PRF G
//     if (RAND_bytes(kp.seed.data(), 16) != 1) {
//         throw std::runtime_error("RAND_bytes(seed) failed");
//     }

//     // 2) Sample random value for the point function at alpha
//     if (RAND_bytes(kp.value.data(), OUT_LEN) != 1) {
//         throw std::runtime_error("RAND_bytes(value) failed");
//     }

//     // 3) Generate PDPF keys that encode a point function at alpha with value "kp.value"
//     PDPF_Gen(P, alpha, kp.value, kp.k0, kp.k1);

//     return kp;
// }

// void P2PRF_Eval0(const P2PRFKeyPair& kp, std::uint64_t x, PRFOut& out)
// {
//     const std::uint64_t N = (std::uint64_t(1) << kp.P.n);
//     if (x >= N) {
//         throw std::runtime_error("P2PRF_Eval0: x out of range");
//     }

//     // Global PRF part
//     PRFOut prf_out{};
//     hmac_prf(kp.seed.data(), x, prf_out);

//     // PDPF share
//     PRFOut share0{};
//     PDPF_Eval(kp.k0, x, share0);

//     // Mask share with PRF output
//     for (std::size_t i = 0; i < OUT_LEN; ++i) {
//         out[i] = static_cast<std::uint8_t>(prf_out[i] ^ share0[i]);
//     }
// }

// void P2PRF_Eval1(const P2PRFKeyPair& kp, std::uint64_t x, PRFOut& out)
// {
//     const std::uint64_t N = (std::uint64_t(1) << kp.P.n);
//     if (x >= N) {
//         throw std::runtime_error("P2PRF_Eval1: x out of range");
//     }

//     // Global PRF part
//     PRFOut prf_out{};
//     hmac_prf(kp.seed.data(), x, prf_out);

//     // PDPF share
//     PRFOut share1{};
//     PDPF_Eval(kp.k1, x, share1);

//     // Mask share with PRF output
//     for (std::size_t i = 0; i < OUT_LEN; ++i) {
//         out[i] = static_cast<std::uint8_t>(prf_out[i] ^ share1[i]);
//     }
// }

// } // namespace p2prf


#include "P2PRF.h"

#include <stdexcept>
#include <cstring>
#include <openssl/hmac.h>
#include <openssl/rand.h>

namespace p2prf {

// -----------------------------------------------------------------------------
// Internal: HMAC-based PRF G(seed, x) -> OUT_LEN bytes
// -----------------------------------------------------------------------------
static inline void hmac_prf(const std::uint8_t seed[16],
                            std::uint64_t x,
                            PRFOut& out)
{
    std::uint8_t x_bytes[8];
    std::memcpy(x_bytes, &x, sizeof(x));

    unsigned int len = 0;
    std::uint8_t full_digest[32]; // SHA256 output

    HMAC(EVP_sha256(),
         seed, 16,
         x_bytes, 8,
         full_digest, &len);

    // Take first OUT_LEN bytes
    std::memcpy(out.data(), full_digest, OUT_LEN);
}

// -----------------------------------------------------------------------------
// PDPF: Simple small-domain construction with PRF-based shares
//
// We keep the same logic as your version:
//
//   - sample a random seed0
//   - define share0[x] = HMAC(seed0, x)
//   - share1[x] = share0[x] for all x != alpha
//   - share1[alpha] = share0[alpha] XOR value
// -----------------------------------------------------------------------------

void PDPF_Gen(const SmallDomainParams& P,
              std::uint64_t alpha,
              const PRFOut& value,
              PDPFKey& k0,
              PDPFKey& k1)
{
    const std::uint64_t N = (std::uint64_t(1) << P.n);
    if (alpha >= N) {
        throw std::runtime_error("PDPF_Gen: alpha out of range");
    }

    k0.P = P;
    k1.P = P;
    k0.table.resize(N);
    k1.table.resize(N);

    // Seed for PRF that generates share0(x)
    std::array<std::uint8_t, 16> seed0;
    if (RAND_bytes(seed0.data(), 16) != 1) {
        throw std::runtime_error("RAND_bytes(seed0) failed");
    }

    // Fill share0(x) = HMAC(seed0, x)
    for (std::uint64_t x = 0; x < N; ++x) {
        hmac_prf(seed0.data(), x, k0.table[x]);
    }

    // share1(x) = share0(x) for all x
    k1.table = k0.table;

    // At alpha: share1(alpha) = share0(alpha) XOR value
    PRFOut &share0_alpha = k0.table[alpha];
    PRFOut &share1_alpha = k1.table[alpha];
    for (std::size_t i = 0; i < OUT_LEN; ++i) {
        share1_alpha[i] =
            static_cast<std::uint8_t>(share0_alpha[i] ^ value[i]);
    }
}

void PDPF_Eval(const PDPFKey& k, std::uint64_t x, PRFOut& out)
{
    const std::uint64_t N = (std::uint64_t(1) << k.P.n);
    if (x >= N) {
        throw std::runtime_error("PDPF_Eval: x out of range");
    }
    out = k.table[x];
}

// -----------------------------------------------------------------------------
// P2PRF: Built from PDPF + HMAC-PRF masking
// -----------------------------------------------------------------------------

P2PRFKeyPair P2PRF_Gen(const SmallDomainParams& P, std::uint64_t alpha)
{
    const std::uint64_t N = (std::uint64_t(1) << P.n);
    if (alpha >= N) {
        throw std::runtime_error("P2PRF_Gen: alpha out of range");
    }

    P2PRFKeyPair kp;
    kp.P     = P;
    kp.alpha = alpha;

    // 1) Sample HMAC seed for the global PRF G
    if (RAND_bytes(kp.seed.data(), 16) != 1) {
        throw std::runtime_error("RAND_bytes(seed) failed");
    }

    // 2) Sample random value for the point function at alpha
    if (RAND_bytes(kp.value.data(), OUT_LEN) != 1) {
        throw std::runtime_error("RAND_bytes(value) failed");
    }

    // 3) Generate PDPF keys that encode a point function at alpha with value "kp.value"
    PDPF_Gen(P, alpha, kp.value, kp.k0, kp.k1);

    return kp;
}

static inline void p2prf_eval(const P2PRFKeyPair& kp,
                              std::uint64_t x,
                              const PDPFKey& k_share,
                              PRFOut& out)
{
    const std::uint64_t N = (std::uint64_t(1) << kp.P.n);
    if (x >= N) {
        throw std::runtime_error("P2PRF_Eval: x out of range");
    }

    // Global PRF part
    PRFOut prf_out{};
    hmac_prf(kp.seed.data(), x, prf_out);

    // PDPF share
    PRFOut share{};
    PDPF_Eval(k_share, x, share);

    // Mask share with PRF output
    for (std::size_t i = 0; i < OUT_LEN; ++i) {
        out[i] = static_cast<std::uint8_t>(prf_out[i] ^ share[i]);
    }
}

void P2PRF_Eval0(const P2PRFKeyPair& kp, std::uint64_t x, PRFOut& out)
{
    p2prf_eval(kp, x, kp.k0, out);
}

void P2PRF_Eval1(const P2PRFKeyPair& kp, std::uint64_t x, PRFOut& out)
{
    p2prf_eval(kp, x, kp.k1, out);
}

} // namespace p2prf
