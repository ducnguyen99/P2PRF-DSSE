#include "S2PEClientHandler.h"
#include "../P2PRF/Core/P2PRF.h"

S2PEClientHandler::S2PEClientHandler() {
    server = new S2PEServerHandler();

    // 🔧 Fixed small-domain parameters (same as before in key_gen)
    P_.n = 6;                     // N = 2^4 = 16 points (tune later if needed)
    const std::uint64_t N = (1ULL << P_.n);

    p2prf_table_.resize(N);

    for (std::uint64_t alpha = 0; alpha < N; ++alpha) {
        p2prf_table_[alpha] = p2prf::P2PRF_Gen(P_, alpha);
    }
}

S2PEClientHandler::~S2PEClientHandler() {
    delete server;
}



void S2PEClientHandler::update(OP op,
                               const std::string& keyword,
                               int ind,
                               state& s)
{
    if (op != INS) {

        return;
    }

    // Encrypt label = IV || Enc_k1(ind)
    uint8_t label[AES_BLOCK_SIZE + sizeof(int)];
    std::memcpy(label, iv, AES_BLOCK_SIZE);
    aes_encrypt(
        reinterpret_cast<uint8_t*>(&ind),
        sizeof(int),
        key1,
        label,
        label + AES_BLOCK_SIZE
    );

    // Serialize label once, reuse everywhere
    const std::string label_str(
        reinterpret_cast<char*>(label),
        AES_BLOCK_SIZE + sizeof(int)
    );

    // Common xtag length: AES block + (uint32_t h_index + int cnt)
    constexpr std::size_t XTAG_LEN =
        AES_BLOCK_SIZE + sizeof(uint32_t) + sizeof(int);

    // === 1) Handle "old" indices in s.list to keep seed consistent ===
    if (s.cnt > 0) {
        for (uint32_t idx : s.list) {
          // cout << "cnt " << s.cnt << endl;
          // ptxt_xtag = idx || s.cnt
          uint8_t tmp[sizeof(idx) + sizeof(int)];
          std::memcpy(tmp, &idx, sizeof(idx));
          std::memcpy(tmp + sizeof(idx), &s.cnt, sizeof(int));

          // e_tmp = IV || Enc_k1(tmp)
          uint8_t e_tmp[XTAG_LEN];
          std::memcpy(e_tmp, iv, AES_BLOCK_SIZE);
          aes_encrypt(
              tmp,
              sizeof(tmp),
              key1,
              e_tmp,
              e_tmp + AES_BLOCK_SIZE);

          // ptxt_xtag2 = idx || (s.cnt + 1)
          const int c = s.cnt + 1;
          uint8_t tmp2[sizeof(idx) + sizeof(int)];
          std::memcpy(tmp2, &idx, sizeof(idx));
          std::memcpy(tmp2 + sizeof(idx), &c, sizeof(int));

          // e_tmp2 = IV || Enc_k1(tmp2)
          uint8_t e_tmp2[XTAG_LEN];
          std::memcpy(e_tmp2, iv, AES_BLOCK_SIZE);
          aes_encrypt(
              tmp2,
              sizeof(tmp2),
              key1,
              e_tmp2,
              e_tmp2 + AES_BLOCK_SIZE);

          // xor_res = e_tmp ⊕ e_tmp2
          uint8_t xor_res[XTAG_LEN];
          for (std::size_t i = 0; i < XTAG_LEN; ++i)
          {
            xor_res[i] = static_cast<uint8_t>(e_tmp[i] ^ e_tmp2[i]);
          }

            // XOR into s.seed
            if (s.seed.size() < XTAG_LEN) {
                s.seed.resize(XTAG_LEN, 0);
            }
            for (std::size_t i = 0; i < XTAG_LEN; ++i) {
                s.seed[i] ^= xor_res[i];
            }

            // Send to server: (label, idx, xor_res)
            const std::string xtag_str(
                reinterpret_cast<char*>(xor_res),
                XTAG_LEN
            );
                        std::string index_str(
                reinterpret_cast<char*>(&idx),
                sizeof(idx)
            );
            server->add_entries(label_str, index_str, xtag_str);
        }
    }

    // === 2) Handle current (keyword, ind) ===

    // 1) Build index = keyword || ind
    const std::size_t idx_len = keyword.size() + sizeof(int);
    std::vector<uint8_t> index(idx_len);
    std::memcpy(index.data(), keyword.data(), keyword.size());
    std::memcpy(index.data() + keyword.size(), &ind, sizeof(int));

    // 2) h_index = Hash(index)
    uint32_t h_index = SpookyHash::Hash32(index.data(), idx_len, 0);

    // 3) ptxt_xtag = h_index || s.cnt
    uint8_t ptxt_xtag[sizeof(h_index) + sizeof(int)];
    std::memcpy(ptxt_xtag, &h_index, sizeof(h_index));
    std::memcpy(ptxt_xtag + sizeof(h_index), &s.cnt, sizeof(int));

    // 4) xtag = IV || Enc_k1(ptxt_xtag)
    uint8_t xtag[XTAG_LEN];
    std::memcpy(xtag, iv, AES_BLOCK_SIZE);
    aes_encrypt(
        ptxt_xtag,
        sizeof(ptxt_xtag),
        key1,
        xtag,
        xtag + AES_BLOCK_SIZE
    );

    // 5) Update client state in place
    s.cnt += 1;
    s.list.emplace_back(h_index);

    if (s.seed.size() < XTAG_LEN) {
        s.seed.resize(XTAG_LEN, 0);
    }
    for (std::size_t i = 0; i < XTAG_LEN; ++i) {
        s.seed[i] ^= xtag[i];
    }

    // 6) Send (label, h_index, xtag) to server
    const std::string h_index_str(
        reinterpret_cast<char*>(&h_index),
        sizeof(h_index)
    );
    const std::string xtag_str(
        reinterpret_cast<char*>(xtag),
        XTAG_LEN
    );
    server->add_entries(label_str, h_index_str, xtag_str);
}


d1_key S2PEClientHandler::key_gen(int ind,
                                  const std::vector<std::string>& xterm,
                                  const state& s)
{
    using namespace p2prf;

    d1_key dk;

    // --- 0) Global random key for this d1_key (16 bytes demo)
    const char fixed_key[16] = "789012345612345";
    dk.key.assign(fixed_key, sizeof(fixed_key));

    // Normalize seed length to OUT_LEN (pad with zeros)
    std::vector<uint8_t> seed = s.seed;
    if (seed.size() < OUT_LEN) {
        seed.resize(OUT_LEN, 0);
    }


    // 1-byte summary of seed (optional)
    uint8_t seed_xor = 0;
    for (std::size_t i = 0; i < OUT_LEN; ++i) {
        seed_xor ^= seed[i];
    }
    dk.tmp_seed = seed_xor;

    // Domain params already stored in P_
    const std::uint64_t N = (1ULL << P_.n);

    // --- 2) Process each x-term ---
    for (const std::string& keyword : xterm) {
        // 2.1 index = keyword || ind
        const std::size_t idx_len = keyword.size() + sizeof(int);
        std::vector<uint8_t> index(idx_len);
        std::memcpy(index.data(), keyword.data(), keyword.size());
        std::memcpy(index.data() + keyword.size(), &ind, sizeof(int));

        // 2.2 h_index = H(index)
        uint32_t h_index = SpookyHash::Hash32(index.data(), idx_len, 0);
        dk.h_list.emplace_back(h_index);

        // 2.3 ptxt_xtag = h_index || s.cnt
        uint8_t ptxt_xtag[sizeof(h_index) + sizeof(int)];
        std::memcpy(ptxt_xtag, &h_index, sizeof(h_index));
        std::memcpy(ptxt_xtag + sizeof(h_index), &s.cnt, sizeof(int));

        // 2.4 xtag = IV || Enc_k1(ptxt_xtag)
        constexpr std::size_t XTAG_LEN = AES_BLOCK_SIZE + sizeof(ptxt_xtag);
        uint8_t xtag[XTAG_LEN];
        std::memcpy(xtag, iv, AES_BLOCK_SIZE);

        aes_encrypt(
            ptxt_xtag,
            sizeof(ptxt_xtag),
            key1,
            xtag,
            xtag + AES_BLOCK_SIZE
        );

        // 2.5 Map xtag bytes to alpha ∈ [0, N)
        std::uint64_t alpha_raw = 0;
        std::memcpy(&alpha_raw,
                    xtag,
                    std::min<std::size_t>(sizeof(alpha_raw), XTAG_LEN));
        std::uint64_t alpha = alpha_raw % N;

        // 2.6 🔥 Reuse precomputed P2PRF key for this alpha
        const P2PRFKeyPair &kp = p2prf_table_[alpha];
        dk.punc_k.emplace_back(kp);     // copy into this d1_key

        // 2.7 Evaluate P2PRF at alpha
        PRFOut y0{}, y1{};
        P2PRF_Eval0(kp, alpha, y0);
        P2PRF_Eval1(kp, alpha, y1);

        // 2.8 tag = key ⊕ y0 ⊕ y1 ⊕ seed
        PRFOut tag_bytes{};
        for (std::size_t i = 0; i < OUT_LEN; ++i) {
            uint8_t b_key  = static_cast<uint8_t>(dk.key[i % dk.key.size()]);
            uint8_t b_seed = seed[i];
            tag_bytes[i]   = b_key ^ y0[i] ^ y1[i] ^ b_seed;
        }

        dk.tag.emplace_back(
            reinterpret_cast<const char*>(tag_bytes.data()),
            OUT_LEN
        );
    }

    return dk;
}


bool S2PEClientHandler::search(int ind, const d1_key& dk) {
      // Encrypt label = IV || Enc_k1(ind)
    uint8_t label[AES_BLOCK_SIZE + sizeof(int)];
    std::memcpy(label, iv, AES_BLOCK_SIZE);
    aes_encrypt(
        reinterpret_cast<uint8_t*>(&ind),
        sizeof(int),
        key1,
        label,
        label + AES_BLOCK_SIZE
    );

    // Serialize and send to server
    std::string label_str(
        reinterpret_cast<char*>(label),
        AES_BLOCK_SIZE + sizeof(int)
    );

  return server->query(label_str, dk);
}

