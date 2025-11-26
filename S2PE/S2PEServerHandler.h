#ifndef S2PESERVERHANDLER_H
#define S2PESERVERHANDLER_H

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>
extern "C" {
#include "CommonUtil.h"
}
#include "Hash/SpookyV2.h"
#include "../P2PRF/Core/P2PRF.h"

using namespace std;
struct d1_key {
    std::vector<std::string>          tag;      // one tag per x-term (OUT_LEN bytes)
    std::vector<p2prf::P2PRFKeyPair>  punc_k;   // one key pair per x-term
    std::string                       key;      // global pad
    uint8_t                           tmp_seed; // you computed this; we won't rely on it
    std::vector<uint32_t>             h_list;   // NEW: hash index for each x-term
};

struct state {
  int cnt;
  vector<uint8_t> seed;
  vector<uint32_t> list;
};

class S2PEServerHandler
{
public:
  unordered_map<string, unordered_map<string, string>> xmap;
    explicit S2PEServerHandler();
    void add_entries(const string& label, const string& h_index, const string& value);
    // string search(const string& label, uint8_t dk, vector<string> list_label);
    bool query(const std::string& label, const d1_key& dk);
    void debug_dump() const;

};

#endif //AURA_SSESERVERHANDLER_H
