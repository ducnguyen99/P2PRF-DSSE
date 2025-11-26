#ifndef SDSSECQCLIENT_H
#define SDSSECQCLIENT_H

#include <PBC.h>
#include "SSEClientHandler.h"
#include "S2PEClientHandler.h"

extern "C" {
#include "CommonUtil.h"
}



class DSSEClient {
private:
    // keys
    uint8_t *K = (unsigned char*) "0123456789123456";
    uint8_t *K_X = (unsigned char*) "0123456789123456";
    uint8_t *K_I = (unsigned char*) "0123456789654321";
    uint8_t *K_Z = (unsigned char*) "9876543210123456";
    uint8_t *iv = (unsigned char*) "9876543210123456";


    // SSE Instance
    SSEClientHandler *TEDB{};




public:
    // state map
    unordered_map<string, int> CT;

    // state of xset map
    unordered_map<int, state> XEDB_CT;


    explicit DSSEClient(int ins_size, int del_size);
    void update(OP op, const string& keyword, int ind, int cnt);
    vector<int> search(int count, ...);
        S2PEClientHandler *XEDB{};
};


#endif //FBDSSE_SDSSECQCLIENT_H
