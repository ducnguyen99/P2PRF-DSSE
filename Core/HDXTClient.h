#ifndef FBDSSE_SDSSECQCLIENT_H
#define FBDSSE_SDSSECQCLIENT_H

#include <PBC.h>
#include "SSEClientHandler.h"
#include "AUHMEClientHandler.h"
#include <unordered_set>

extern "C" {
#include "CommonUtil.h"
}

class HDXTClient {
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
  unordered_set<string> KW_LIST;
  // unordered_map<string, vector<int>> KW_LIST;
  // state map
  unordered_map<string, int> CT;
  // counter state of XEDB
  int cnt_xedb;
  
  explicit HDXTClient(int ins_size, int del_size);
  void update(OP op, const vector<string>& list_keyword, int ind, int cnt);
  vector<int> search(int count, ...);
      AUHMEClientHandler *XEDB;
};


#endif //FBDSSE_SDSSECQCLIENT_H
