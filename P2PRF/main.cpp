// #include "./Core/P2PRF.h"
// #include <iostream>
// #include <iomanip>

// static void print_hex(const uint8_t* p, size_t n) {
//     std::ios_base::fmtflags f(std::cout.flags());
//     for (size_t i = 0; i < n; ++i) {
//         std::cout << std::hex << std::setw(2) << std::setfill('0')
//                   << static_cast<int>(p[i]);
//     }
//     std::cout.flags(f);
// }

// int main() {
//     using namespace p2prf;

//     // Choose feasible parameters:
//     // N = 2^n bins; M = 2^m preimages per subinstance.
//     AmplifiedParams P;
//     P.L     = 4;    // fewer subinstances → 4x faster than 16
//     P.sub.n = 10;   // N = 2^10 = 1024 bins
//     P.sub.m = 14;   // M = 2^14 = 16384 balls → avg 16 preimages/bin
//     uint64_t alpha = 123; // any < 1024

//     auto keys = P2PRF_Gen(P, alpha);

//     // Evaluate on a non-alpha bin
//     uint64_t x = 2000;
//     PRFOut y0{}, y1{};
//     P2PRF_Eval0(keys, x, y0);
//     P2PRF_Eval1(keys, x, y1);

//     std::cout << "x=" << x << "  eval0^eval1 = ";
//     PRFOut diff{};
//     for (size_t i = 0; i < OUT_LEN; ++i) diff[i] = y0[i] ^ y1[i];
//     print_hex(diff.data(), diff.size());
//     std::cout << "\n";

//     // Evaluate at alpha (punctured point)
//     x = alpha;
//     P2PRF_Eval0(keys, x, y0);
//     P2PRF_Eval1(keys, x, y1);
//     std::cout << "alpha=" << alpha << "  eval0^eval1 = ";
//     for (size_t i = 0; i < OUT_LEN; ++i) diff[i] = y0[i] ^ y1[i];
//     print_hex(diff.data(), diff.size());
//     std::cout << "\n";

//     // In typical usage, eval0^eval1 differs by the removed contribution at x=alpha.
//     // For x != alpha, the distributions align (up to parity under the chosen tag model).
//     return 0;
// }
