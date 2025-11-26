#include "DSSEClient.h"


DSSEClient::DSSEClient(int ins_size, int del_size) {

    TEDB = new SSEClientHandler(ins_size, del_size);
    XEDB = new S2PEClientHandler();
}

void DSSEClient::update(OP op, const std::string& keyword, int ind, int cnt) {
    if (CT.find(keyword) == CT.end()) {
        // counter map
        CT[keyword] = -1;
    }
    // update CT
    int c = CT[keyword] + 1;
    CT[keyword] = c;

    // generate the key for w
    uint8_t K_w[DIGEST_SIZE];
    hmac_digest((unsigned char *) keyword.c_str(), keyword.size(), K, AES_BLOCK_SIZE, K_w);

    // compute TSet values
    // encrypt the id
    uint8_t encrypted_id[AES_BLOCK_SIZE + sizeof(int)];
    memcpy(encrypted_id, iv, AES_BLOCK_SIZE);
    aes_encrypt((uint8_t*) &ind, sizeof(int),
                K_w, encrypted_id,
                encrypted_id + AES_BLOCK_SIZE);
    uint8_t eyc[sizeof(encrypted_id)];
    memcpy(eyc, encrypted_id, sizeof(encrypted_id));
    TEDB->update(op, keyword, ind, eyc, sizeof(eyc));

    // Get or create state for this keyword
    state& st = XEDB_CT[ind];

    if (st.cnt == 0 && st.seed.empty() && st.list.empty()) {
      st.cnt = 0; // or st.cnt = cnt;
      st.seed.clear();
      st.list.clear();
    }

    // --- XEDB part: in-place update ---
    XEDB->update(op, keyword, ind, st);
    // XEDB->server->debug_dump();
}


// void DSSEClient::update(OP op, const string& keyword, int ind, int cnt) {
//     if (CT.find(keyword) == CT.end()) {
//         // counter map
//         CT[keyword].cnt = 1;
//         CT[keyword].seed = {0};
//         CT[keyword].list = {};
//     };

//     // generate the key for w
//     uint8_t K_w[DIGEST_SIZE];
//     hmac_digest((unsigned char *) keyword.c_str(), keyword.size(), K, AES_BLOCK_SIZE, K_w);

//     // compute TSet values
//     // encrypt the id
//     uint8_t encrypted_id[AES_BLOCK_SIZE + sizeof(int)];
//     memcpy(encrypted_id, iv, AES_BLOCK_SIZE);
//     aes_encrypt((uint8_t*) &ind, sizeof(int),
//                 K_w, encrypted_id,
//                 encrypted_id + AES_BLOCK_SIZE);
//     uint8_t eyc[sizeof(encrypted_id)];
//     memcpy(eyc, encrypted_id, sizeof(encrypted_id));
//     TEDB->update(op, keyword, ind, eyc, sizeof(eyc));

//     state tmp = XEDB->update(op, keyword, ind, CT[keyword]);
//     CT[keyword].cnt = tmp.cnt;
//     CT[keyword].list = tmp.list;
//     CT[keyword].seed = tmp.seed;


// }

vector<int> DSSEClient::search(int count, ...) {
    vector<int> tset_res;
    vector<int> final_res;
        
    // xtoken list
    // vector<vector<GT>> xtoken_list;         // xtoken list (GT element list)

    // start to read the keyword list
    va_list keyword_list;
    va_start(keyword_list, count);
    string sterm = string(va_arg(keyword_list, char*));
    // if sterm is never inserted, return an empty vector
    if (CT.find(sterm) == CT.end()) {
      cout << "return1" << endl;
      return {};
    }



        vector<string> xterms;
    if(count > 1) {
      string xterm = string(va_arg(keyword_list, char*));
      // cout << xterm << endl;
      // read all xterms
      for (int i = 0; i < count - 1; i++) {
        // cout << xterm + to_string(i) << endl;
        xterms.emplace_back(xterm + to_string(i));
      }
    }

    va_end(keyword_list);

    // invoke search (server part)
    // 1. query TEDB for TSets
    auto Res_T = TEDB->search(sterm);
    if(Res_T.empty()) {
      std::cout << "return" << std::endl;
        return {};
    }

    // std::cout << Res_T.size() << std::endl;


  
    // 3. search intersections in TSet
    vector<uint8*> encrypted_res_list;
    for(const string& t_tuple : Res_T) {
        auto flag = true;
        if(flag) {
            // add to res set
            encrypted_res_list.emplace_back((uint8*) t_tuple.c_str());
        }
    }
    
    // decrypt e locally
    // generate the key for sterm


    uint8_t K_w[DIGEST_SIZE];
    hmac_digest((unsigned char *) sterm.c_str(), sterm.size(), K, AES_BLOCK_SIZE, K_w);
    for (auto encrypted_res : encrypted_res_list) {
        int ind;
        aes_decrypt(encrypted_res + AES_BLOCK_SIZE, sizeof(int),
                    K_w, encrypted_res,
                    (uint8_t*)&ind);
        tset_res.push_back(ind);

        // cout << "decrypted: " << ind << endl;

        }

      for (int ind : tset_res) {
            // Get or create state for this keyword
        state& st = XEDB_CT[ind];
        d1_key dk = XEDB->key_gen(ind, xterms, st);

        if (XEDB->search(ind, dk)) final_res.emplace_back(ind);
      }

        return final_res;
}


