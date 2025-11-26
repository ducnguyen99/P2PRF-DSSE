#include "AUHMEServerHandler.h"
#include "Hash/SpookyV2.h"
#include <vector>
#include <iostream>
#include <cstring>

// Same constant as in client
static constexpr std::size_t RAND_NUM_LEN = 16;

AUHMEServerHandler::AUHMEServerHandler() {
    xmap.clear();
}

void AUHMEServerHandler::add_entries(const std::string& label,
                                     const std::string& value)
{
    // Overwrite or insert label → value
    xmap[label] = value;
}

bool AUHMEServerHandler::query(const d_key &dk) {
    if (dk.list_label.empty()) {
        // No labels → no constraint → fail
        return false;
    }

    // Ensure first label exists and grab its value length
    auto it0 = xmap.find(dk.list_label[0]);
    if (it0 == xmap.end()) {
        return false;
    }

    const std::size_t len = it0->second.size();
    std::vector<uint8_t> xor_res(len, 0);

    // XOR all values in xmap[label] for labels listed in dk.list_label
    for (const std::string &label : dk.list_label) {
        auto it = xmap.find(label);
        if (it == xmap.end()) {
            // Missing label → fail
            return false;
        }

        const std::string &value = it->second;
        if (value.size() != len) {
            // Inconsistent length → fail
            return false;
        }

        const uint8_t *enc_value =
            reinterpret_cast<const uint8_t*>(value.data());

        for (std::size_t i = 0; i < len; ++i) {
            xor_res[i] ^= enc_value[i];
        }
    }

    // Compute res = Hash(rand_num || xor_res)
    std::vector<uint8_t> h_val(RAND_NUM_LEN + xor_res.size());
    std::memcpy(h_val.data(), dk.rand_num, RAND_NUM_LEN);
    std::memcpy(h_val.data() + RAND_NUM_LEN, xor_res.data(), xor_res.size());

    uint32_t res = SpookyHash::Hash32(
        h_val.data(),
        h_val.size(),
        0
    );
    // cout << " no early " << endl;
    return (res == dk.key);
}
