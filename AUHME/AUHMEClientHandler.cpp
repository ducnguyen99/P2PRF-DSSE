#include "AUHMEClientHandler.h"
#include "Hash/SpookyV2.h"
#include <iostream>
#include <vector>
#include <cstring>

// We know rand_num is "7890123456123456" (16 bytes) in d_key
static constexpr std::size_t RAND_NUM_LEN = 16;

AUHMEClientHandler::AUHMEClientHandler() {
    server = new AUHMEServerHandler();
}

AUHMEClientHandler::~AUHMEClientHandler() {
    delete server;
}

void AUHMEClientHandler::update(OP op,
                                const std::string& keyword,
                                int ind,
                                int cnt)
{

    if(op == INS) {
    const std::size_t kw_len = keyword.size();
    const std::size_t LABEL_SIZE = AES_BLOCK_SIZE + kw_len;

    // Encrypt label = Enc_{key1}(keyword) with IV
    uint8_t label[LABEL_SIZE];
    std::memcpy(label, iv, AES_BLOCK_SIZE);
    aes_encrypt(
        (uint8_t*) (keyword.data()),
        kw_len,
        key1,
        label,                     // IV buffer (already holds iv)
        label + AES_BLOCK_SIZE     // ciphertext output
    );

    // Encrypt (label || cnt) under key3
    const std::size_t PTXT_CNT_SIZE = LABEL_SIZE + sizeof(int);
    uint8_t ptxt_label_cnt[PTXT_CNT_SIZE];
    std::memcpy(ptxt_label_cnt, label, LABEL_SIZE);
    std::memcpy(ptxt_label_cnt + LABEL_SIZE, &cnt, sizeof(int));

    const std::size_t ENC_CNT_SIZE = AES_BLOCK_SIZE + PTXT_CNT_SIZE;
    uint8_t enc_label_cnt[ENC_CNT_SIZE];
    std::memcpy(enc_label_cnt, iv, AES_BLOCK_SIZE);
    aes_encrypt(
        ptxt_label_cnt,
        PTXT_CNT_SIZE,
        key3,
        enc_label_cnt,                   // IV buffer
        enc_label_cnt + AES_BLOCK_SIZE   // ciphertext
    );

    // Encrypt (label || value=ind) under key2
    uint8_t ptxt_label_value[PTXT_CNT_SIZE]; // same size: LABEL_SIZE + sizeof(int)
    std::memcpy(ptxt_label_value, label, LABEL_SIZE);
    std::memcpy(ptxt_label_value + LABEL_SIZE, &ind, sizeof(int));

    uint8_t enc_label_value[ENC_CNT_SIZE];
    std::memcpy(enc_label_value, iv, AES_BLOCK_SIZE);
    aes_encrypt(
        ptxt_label_value,
        PTXT_CNT_SIZE,
        key2,
        enc_label_value,                 // IV buffer
        enc_label_value + AES_BLOCK_SIZE // ciphertext
    );

    // XOR Enc(label||value) with Enc(label||cnt)
    uint8_t result[ENC_CNT_SIZE];
    for (std::size_t i = 0; i < ENC_CNT_SIZE; ++i) {
        result[i] = enc_label_value[i] ^ enc_label_cnt[i];
    }

    std::string label_str(
        reinterpret_cast<char*>(label),
        LABEL_SIZE
    );
    std::string value_str(
        reinterpret_cast<char*>(result),
        ENC_CNT_SIZE
    );

    server->add_entries(label_str, value_str);

    }
   
}

d_key AUHMEClientHandler::key_gen(const std::unordered_map<std::string, int> &map,
                                  int cnt)
{
    d_key dk;

    bool initialized = false;
    std::vector<uint8_t> xor_acc;  // accumulator for XOR of (label||value)^(label||cnt)

    for (const auto &entry : map) {
        const std::string &key = entry.first;
        const int          val = entry.second;

        const std::size_t key_len     = key.size();
        const std::size_t LABEL_SIZE  = AES_BLOCK_SIZE + key_len;
        const std::size_t PTXT_SIZE   = LABEL_SIZE + sizeof(int);
        const std::size_t ENC_SIZE    = AES_BLOCK_SIZE + PTXT_SIZE;

        // Encrypt label = Enc_{key1}(key)
        uint8_t label[LABEL_SIZE];
        std::memcpy(label, iv, AES_BLOCK_SIZE);
        aes_encrypt(
            (uint8_t*)(key.data()),
            key_len,
            key1,
            label,                     // IV buffer
            label + AES_BLOCK_SIZE     // ciphertext
        );

        // Encrypt (label || cnt) under key3
        uint8_t ptxt_label_cnt[PTXT_SIZE];
        std::memcpy(ptxt_label_cnt, label, LABEL_SIZE);
        std::memcpy(ptxt_label_cnt + LABEL_SIZE, &cnt, sizeof(int));

        uint8_t enc_label_cnt[ENC_SIZE];
        std::memcpy(enc_label_cnt, iv, AES_BLOCK_SIZE);
        aes_encrypt(
            ptxt_label_cnt,
            PTXT_SIZE,
            key3,
            enc_label_cnt,                   // IV buffer
            enc_label_cnt + AES_BLOCK_SIZE   // ciphertext
        );

        // Encrypt (label || value=val) under key2
        uint8_t ptxt_label_value[PTXT_SIZE];
        std::memcpy(ptxt_label_value, label, LABEL_SIZE);
        std::memcpy(ptxt_label_value + LABEL_SIZE, &val, sizeof(int));

        uint8_t enc_label_value[ENC_SIZE];
        std::memcpy(enc_label_value, iv, AES_BLOCK_SIZE);
        aes_encrypt(
            ptxt_label_value,
            PTXT_SIZE,
            key2,
            enc_label_value,                 // IV buffer
            enc_label_value + AES_BLOCK_SIZE // ciphertext
        );

        // XOR Enc(label||value) with Enc(label||cnt)
        uint8_t xor_lv_lcnt[ENC_SIZE];
        for (std::size_t i = 0; i < ENC_SIZE; ++i) {
            xor_lv_lcnt[i] = enc_label_value[i] ^ enc_label_cnt[i];
        }

        // Initialize or XOR into accumulator
        if (!initialized) {
            xor_acc.assign(xor_lv_lcnt, xor_lv_lcnt + ENC_SIZE);
            initialized = true;
        } else {
            for (std::size_t i = 0; i < xor_acc.size(); ++i) {
                xor_acc[i] ^= xor_lv_lcnt[i];
            }
        }

        // Track labels so server uses the same subset
        std::string label_str(
            reinterpret_cast<char*>(label),
            LABEL_SIZE
        );
        dk.list_label.emplace_back(std::move(label_str));
    }

    if (!initialized) {
        // No entries → no constraint
        dk.key = 0;
        return dk;
    }

    // Compute dk.key = Hash(rand_num || xor_acc)
    std::vector<uint8_t> h_val(RAND_NUM_LEN + xor_acc.size());
    std::memcpy(h_val.data(), dk.rand_num, RAND_NUM_LEN);
    std::memcpy(h_val.data() + RAND_NUM_LEN, xor_acc.data(), xor_acc.size());

    uint32_t res = SpookyHash::Hash32(
        h_val.data(),
        h_val.size(),
        0
    );

    dk.key = res;
    return dk;
}

bool AUHMEClientHandler::search(const d_key &dk) {
    return server->query(dk);
}
