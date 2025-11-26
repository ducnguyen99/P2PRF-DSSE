#include "GGM.h"
#include <openssl/evp.h>
#include <cstring>
#include <stdexcept>

namespace ggm {

static void aes_ctr_block(const uint8_t key[SEED_LEN],
                          uint64_t counter,
                          uint8_t out[16]) {
    uint8_t iv[16] = {0};
    // big-endian counter in last 8 bytes
    for (int i = 0; i < 8; ++i) iv[15 - i] = static_cast<uint8_t>((counter >> (8*i)) & 0xFF);

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) throw std::runtime_error("EVP_CIPHER_CTX_new failed");
    if (EVP_EncryptInit_ex(ctx, EVP_aes_128_ctr(), nullptr, key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx); throw std::runtime_error("EncryptInit failed");
    }
    int outlen = 0, tmplen = 0;
    uint8_t zero[16] = {0};
    if (EVP_EncryptUpdate(ctx, out, &outlen, zero, 16) != 1 || outlen != 16) {
        EVP_CIPHER_CTX_free(ctx); throw std::runtime_error("EncryptUpdate failed");
    }
    if (EVP_EncryptFinal_ex(ctx, out + outlen, &tmplen) != 1) {
        EVP_CIPHER_CTX_free(ctx); throw std::runtime_error("EncryptFinal failed");
    }
    EVP_CIPHER_CTX_free(ctx);
}

bool Split(const Seed& parent, Seed& left, Seed& right) {
    uint8_t l[16], r[16];
    aes_ctr_block(parent.data(), 0, l);
    aes_ctr_block(parent.data(), 1, r);
    std::memcpy(left.data(),  l, 16);
    std::memcpy(right.data(), r, 16);
    return true;
}

// AES-ECB with a fixed public key as extractor
static const uint8_t OUT_KEY[16] = {0};
static void aes_ecb_oneshot(const uint8_t key[16],
                            const uint8_t in[16],
                            uint8_t out[16]) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) throw std::runtime_error("EVP_CIPHER_CTX_new failed");
    if (EVP_EncryptInit_ex(ctx, EVP_aes_128_ecb(), nullptr, key, nullptr) != 1) {
        EVP_CIPHER_CTX_free(ctx); throw std::runtime_error("ECB init failed");
    }
    EVP_CIPHER_CTX_set_padding(ctx, 0);
    int outlen = 0, tmplen = 0;
    if (EVP_EncryptUpdate(ctx, out, &outlen, in, 16) != 1) {
        EVP_CIPHER_CTX_free(ctx); throw std::runtime_error("ECB update failed");
    }
    if (EVP_EncryptFinal_ex(ctx, out + outlen, &tmplen) != 1) {
        EVP_CIPHER_CTX_free(ctx); throw std::runtime_error("ECB final failed");
    }
    EVP_CIPHER_CTX_free(ctx);
}

Output Out(const Seed& leaf) {
    Output y{};
    aes_ecb_oneshot(OUT_KEY, leaf.data(), y.data());
    return y;
}

bool Next(const Seed& cur, uint8_t bit, Seed& nxt) {
    Seed L, R;
    if (!Split(cur, L, R)) return false;
    nxt = (bit == 0) ? L : R;
    return true;
}

std::vector<uint8_t> BitsFromIndex(uint64_t x, uint32_t n) {
    std::vector<uint8_t> bits(n);
    for (int i = static_cast<int>(n) - 1; i >= 0; --i) {
        bits[i] = static_cast<uint8_t>(x & 1);
        x >>= 1;
    }
    return bits;
}

} // namespace ggm
