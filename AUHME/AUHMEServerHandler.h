#ifndef AUHMESERVERHANDLER_H
#define AUHMESERVERHANDLER_H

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

using namespace std;

struct d_key {
  // Fixed 16-byte randomizer
  uint8_t *rand_num = (unsigned char*) "7890123456123456";

  uint32_t        key;        // target hash value
  vector<string>  list_label; // labels to be involved in the XOR on server
};

class AUHMEServerHandler {
private:


public:
    unordered_map<string, string> xmap;
    explicit AUHMEServerHandler();
    void add_entries(const string& key, const string& value);

    // query against a given d_key
    bool query(const d_key &dk);
};

#endif // AUHMESERVERHANDLER_H
