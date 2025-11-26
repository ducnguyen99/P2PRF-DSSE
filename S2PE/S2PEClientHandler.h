#ifndef S2PECLIENTHANDLER_H
#define S2PECLIENTHANDLER_H


#include "S2PEServerHandler.h"
#include "Hash/SpookyV2.h"




class S2PEClientHandler
{
private:
    uint8_t *key1 = (unsigned char*) "0123456789123456";
    uint8_t *key2 = (unsigned char*) "0123456789456123";
    uint8_t *key3 = (unsigned char*) "7890123456123456";
    uint8_t *iv = (unsigned char*) "0123456789123456";

        // 🔥 NEW: fixed small-domain params + precomputed keys
    p2prf::SmallDomainParams                 P_;
    std::vector<p2prf::P2PRFKeyPair>         p2prf_table_;  // size = 2^P_.n
    int cnt = 0;


public:
    S2PEClientHandler();
    ~S2PEClientHandler();
    d1_key key_gen(int ind, const vector<string>& xterm, const state& s);
        S2PEServerHandler *server;

// new
void update(OP op, const std::string& keyword, int ind, state& s);
    bool search(int ind, const d1_key& dk);
};

#endif 