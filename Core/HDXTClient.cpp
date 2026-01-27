#include "HDXTClient.h"


HDXTClient::HDXTClient(int ins_size, int del_size) {

    TEDB = new SSEClientHandler(ins_size, del_size);
    XEDB = new AUHMEClientHandler();
    cnt_xedb = 1000;
}

void HDXTClient::update(OP op, const vector<string>& list_keyword, int ind, int cnt) {
  for(string keyword : list_keyword) {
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
  }

  for(const auto& kw : KW_LIST) {
    cout << "kw: " << kw << endl;
    auto it = find(list_keyword.begin(), list_keyword.end(), kw);
    uint8_t kw_id[kw.size() + sizeof(int)];
    memcpy(kw_id, (uint8_t*) kw.c_str(), kw.size());
    memcpy(kw_id + kw.size(), (uint8_t*) &ind, sizeof(int));

    string kw_id_str((char *)kw_id, kw.size() + sizeof(int));
    if (it != list_keyword.end())
      {
        cout << ind << "||" << kw << ": 1" << endl;
        XEDB->update(op, kw_id_str, 1, cnt_xedb);
      }
      else
      {
        cout << ind << "||" << kw << ": 0" << endl;
        cout << "update2" << endl;
        XEDB->update(op, kw_id_str, 0, cnt_xedb);
      }
  }
    

    // uint8_t kw_id[keyword.size() + sizeof(int)];
    // memcpy(kw_id, (uint8_t*) keyword.c_str(), keyword.size());
    // memcpy(kw_id + keyword.size(), (uint8_t*) &ind, sizeof(int));

    // string kw_id_str((char *)kw_id, keyword.size() + sizeof(int));
    // for(const auto& [kw, val] : KW_LIST) {
    //   auto it = find(val.begin(), val.end(), ind);

    //   if (it != val.end())
    //   {
    //     // cout << ind << "||" << kw << ": 1" << endl;
    //     XEDB->update(op, kw_id_str, 1, cnt_xedb);
    //   }
    //   else
    //   {
    //     // cout << ind << "||" << kw << ": 0" << endl;
    //     // cout << "update2" << endl;
    //     XEDB->update(op, kw_id_str, 0, cnt_xedb);
    //   }
    // }
    
}

vector<int> HDXTClient::search(int count, ...) {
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
        unordered_map<string, int> kw_id_map;

        for (const string &xterm : xterms)
        {
          // cout << xterm << endl;
          uint8_t kw_id[xterm.size() + sizeof(int)];
          memcpy(kw_id, (uint8_t*) xterm.c_str(), xterm.size());
          memcpy(kw_id + xterm.size(), (uint8_t*) &ind, sizeof(int));
          string label_str((char *)kw_id, xterm.size() + sizeof(int)); 
          kw_id_map[label_str] = 1;
        }

        d_key dk = XEDB->key_gen(kw_id_map, 1000);

        if (XEDB->search(dk)) final_res.emplace_back(ind);
      }

        return final_res;
}


