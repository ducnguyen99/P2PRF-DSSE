#include "S2PEServerHandler.h"
#include "../P2PRF/Core/P2PRF.h"
#include <iomanip>

S2PEServerHandler::S2PEServerHandler() {
  xmap.clear();
}

// void S2PEServerHandler::add_entries(const string& label, const string& h_index, const string& value) {
//   xmap[label][h_index] = xmap[label][h_index] ^ value;
  
// }


static std::string to_hex(const std::string& s)
{
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (unsigned char c : s) {
        oss << std::setw(2) << (int)c;
    }
    return oss.str();
}

void S2PEServerHandler::add_entries(const std::string& label,
                                    const std::string& h_index,
                                    const std::string& value)
{
    // Get reference to the inner map for this label
    auto& inner = xmap[label];

    // Get reference to the stored value for this (label, h_index) pair
    std::string& cur = inner[h_index];

    // If this is the first time, initialize cur as all zeros with same length as value
    if (cur.empty()) {
        cur.assign(value.size(), '\0');
    }

    // If lengths differ, you need to decide a policy.
    // Easiest: resize cur to match value, padding with zeros if needed.
    if (cur.size() < value.size()) {
        cur.resize(value.size(), '\0');
    }

    // XOR value into cur byte-wise
    for (std::size_t i = 0; i < value.size(); ++i) {
        cur[i] ^= value[i];
    }
}

// string S2PEServerHandler::search(const string& label, uint8_t dk, vector<string> list_label) {
//   auto it = xmap.find(label);  // try to find key
//   // cout << map[label] << endl;
//   query(dk, list_label);
//   return xmap[label];
// }

void S2PEServerHandler::debug_dump() const
{
    std::cout << "\n===== XMAP DUMP =====\n";

    for (const auto& [label, inner] : xmap)
    {
        std::cout << "Label (hex) = " << to_hex(label)
                  << "  [size=" << label.size() << "]\n";

        for (const auto& [hidx, val] : inner)
        {
            std::cout << "  h_index (hex) = " << to_hex(hidx)
                      << "  [size=" << hidx.size() << "]\n";

            std::cout << "    value (hex) = " << to_hex(val)
                      << "  [size=" << val.size() << "]\n";
        }
        std::cout << "\n";
    }

    std::cout << "===== END DUMP =====\n";
}



bool S2PEServerHandler::query(const std::string& label, const d1_key& dk)
{
    using namespace p2prf;

    // 1) Look up this label in the XSet
    auto it_label = xmap.find(label);
    if (it_label == xmap.end()) {
        // No XSet data for this document
        return false;
    }

    const auto& inner = it_label->second;
    if (inner.empty()) {
        return false;
    }

    // 2) Ensure all x-term hash indices are present for this label
    //    (This is what filters out docs that don't contain "bob", etc.)
    for (uint32_t h_idx : dk.h_list) {
        std::string hidx_key(
            reinterpret_cast<const char*>(&h_idx),
            sizeof(h_idx)
        );

        if (inner.find(hidx_key) == inner.end()) {
            // This document never had this x-term ⇒ conjunctive query fails
            return false;
        }
    }

    // 3) Aggregate server-side seed by XOR-ing all stored values for this label
    //    (matches how S2PEClientHandler::update maintains s.seed).
    const std::size_t lambda_bytes = inner.begin()->second.size();
    std::vector<uint8_t> seed_server_raw(lambda_bytes, 0);

    for (const auto& [hidx_str, val] : inner) {
        if (val.size() != lambda_bytes) {
            // skip inconsistent sizes
            continue;
        }
        for (std::size_t i = 0; i < lambda_bytes; ++i) {
            seed_server_raw[i] ^= static_cast<uint8_t>(val[i]);
        }
    }

    // Normalize to OUT_LEN bytes (same length as tags / P2PRF output)
    std::vector<uint8_t> seed_server(OUT_LEN, 0);
    const std::size_t copy_len = std::min<std::size_t>(OUT_LEN, lambda_bytes);
    std::memcpy(seed_server.data(), seed_server_raw.data(), copy_len);

    // 4) Sanity check d1_key
    if (dk.tag.empty() ||
        dk.punc_k.size() != dk.tag.size() ||
        dk.key.empty()) {
        return false;
    }

    // 5) Reconstruct the client's seed from each (tag_i, punc_k_i)
    std::vector<uint8_t> seed_client;  // will be set from first x-term

    for (std::size_t i = 0; i < dk.tag.size(); ++i) {
        const std::string&  tag_i = dk.tag[i];
        const P2PRFKeyPair& kp    = dk.punc_k[i];

        if (tag_i.size() != OUT_LEN) {
            return false;
        }

        // Evaluate P2PRF at its puncture point alpha
        const std::uint64_t alpha = kp.alpha;
        PRFOut y0{}, y1{};
        P2PRF_Eval0(kp, alpha, y0);
        P2PRF_Eval1(kp, alpha, y1);

        // seed_i = key ⊕ y0 ⊕ y1 ⊕ tag_i
        std::vector<uint8_t> seed_i(OUT_LEN, 0);
        for (std::size_t j = 0; j < OUT_LEN; ++j) {
            uint8_t b_key = static_cast<uint8_t>(dk.key[j % dk.key.size()]);
            uint8_t b_tag = static_cast<uint8_t>(tag_i[j]);
            seed_i[j]     = b_key ^ y0[j] ^ y1[j] ^ b_tag;
        }

        if (i == 0) {
            seed_client = seed_i;
        } else if (seed_i != seed_client) {
            // Inconsistent tags ⇒ invalid trapdoor
            return false;
        }
    }

    // 6) Final check: compare reconstructed client seed vs server seed
    return (seed_client == seed_server);
}



// bool S2PEServerHandler::query(string label, d1_key dk) {
//    // Get reference to the inner map for this label
//     auto& inner = xmap[label];

    
//     return true;
// }
