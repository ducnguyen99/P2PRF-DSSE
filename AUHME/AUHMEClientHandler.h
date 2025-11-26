#ifndef AUHMECLIENTHANDLER_H
#define AUHMECLIENTHANDLER_H

#include "AUHMEServerHandler.h"
#include "Hash/SpookyV2.h"

class AUHMEClientHandler
{
private:
    // Fixed AES keys and IV (all 16 bytes)
    uint8_t *key1 = (unsigned char*) "0123456789123456";
    uint8_t *key2 = (unsigned char*) "0123456789456123";
    uint8_t *key3 = (unsigned char*) "7890123456123456";
    uint8_t *iv   = (unsigned char*) "0123456789123456";



public:
    AUHMEClientHandler();
    ~AUHMEClientHandler();
        AUHMEServerHandler *server{};

    // Pass map by const reference to avoid copying
    d_key key_gen(const std::unordered_map<std::string, int> &map, int cnt);

    // Logic unchanged
    void update(OP op, const std::string &keyword, int ind, int cnt);

    // Pass d_key by const reference (no copy)
    bool search(const d_key &dk);
};

#endif
