#include <chrono>

#include "Core/HDXTClient.h"
#include "P2PRF/Core/P2PRF.h"
#include "Core/DSSEClient.h"

using namespace chrono;


// ---- Helper functions to estimate storage ----------------------------------

// Approximate memory usage of vector<string> KW_LIST
// static std::size_t estimate_KW_LIST_bytes(const HDXTClient &client) {
//     const auto &v = client.KW_LIST;
//     std::size_t bytes = 0;

//     // vector object itself
//     bytes += sizeof(v);

//     // dynamic array of std::string objects
//     bytes += v.capacity() * sizeof(std::string);

//     // dynamic storage of each string
//     for (const auto &s : v) {
//         bytes += s.capacity() * sizeof(char);
//     }

//     return bytes;
// }
// Estimate storage for the AUHME XSet: AUHMEServerHandler::xmap
static std::size_t estimate_XEDB_xmap_bytes(const HDXTClient &client) {
    // No XEDB attached
    if (!client.XEDB) return 0;

    AUHMEServerHandler *server = client.XEDB->server;
    if (!server) return 0;

    const auto &xmap = server->xmap;  // or server->xmap if you made it public

    std::size_t bytes = 0;

    // Container object itself
    bytes += sizeof(xmap);

    // Each entry: unordered_map<string,string> behaves like:
    //   key:   std::string
    //   value: std::string
    for (const auto &kv : xmap) {
        // pair<string,string> object
        bytes += sizeof(kv);

        // dynamic storage for key string
        bytes += kv.first.capacity() * sizeof(char);

        // dynamic storage for value string
        bytes += kv.second.capacity() * sizeof(char);
    }

    return bytes;
}



// Approximate memory usage of unordered_map<string,int> KW_LIST
static std::size_t estimate_KW_LIST_bytes(const HDXTClient &client) {
    std::size_t bytes = 0;

    // container object
    bytes += sizeof(client.KW_LIST);

    for (const auto &kv : client.KW_LIST) {
        // pair<string,const int> itself
        bytes += sizeof(kv);

        // dynamic storage of the key string
        bytes += kv.first.capacity() * sizeof(char);
        // int value is inside the pair; no extra dynamic memory
    }

    return bytes;
}


// Approximate memory usage of unordered_map<string,int> CT
static std::size_t estimate_CT_bytes(const HDXTClient &client) {
    std::size_t bytes = 0;

    // container object
    bytes += sizeof(client.CT);

    for (const auto &kv : client.CT) {
        // pair<string,const int> itself
        bytes += sizeof(kv);

        // dynamic storage of the key string
        bytes += kv.first.capacity() * sizeof(char);
        // int value is inside the pair; no extra dynamic memory
    }

    return bytes;
}


int main(int argc, char *argv[]) {
    if (argc != 5) {
        cout << "Incorrect Arguments" << endl;
        cout << "The program needs to be run with ./SDSSECQS [w1 size] [w2 size] [Deletion Size]" << endl;
        return -1;
    }

    int w1_size = atoi(argv[1]);
    int xterm_size = atoi(argv[2]);
    int no_xterm = atoi(argv[3]);
    int del_size = atoi(argv[4]);

    HDXTClient hdxt_client(1, del_size);
    
    if(w1_size != 0) hdxt_client.KW_LIST["alice"] = w1_size;

    auto start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    int cnt = 1000;

    for (int i = 0; i < w1_size; i++) {
      hdxt_client.update(INS, "alice", i, cnt);
    }

    for (int i = 0; i < no_xterm; i++) {
      string xterm = "bob" + to_string(i);
      hdxt_client.KW_LIST[xterm] = xterm_size;
      for (int i = 0; i < xterm_size; i++) {

        hdxt_client.update(INS, xterm, i, cnt);
      }
    }



    auto end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();

    cout << "HDXT insert: " << (float)(end - start) / 1000 << " ms" << endl;
    


    std::size_t bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client);
    std::size_t bytes_CT      = estimate_CT_bytes(hdxt_client);
    std::size_t bytes_total   = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client.cnt_xedb);

    cout << "\n=== HDXT Client State Storage (Approximate) ===" << endl;
    cout << "KW_LIST (vector<string>): "
         << bytes_KW_LIST << " bytes ("
         << bytes_KW_LIST / 1024.0 << " KB)" << endl;

    cout << "CT (unordered_map<string,int>): "
         << bytes_CT << " bytes ("
         << bytes_CT / 1024.0 << " KB)" << endl;

    cout << "Total HDXT client-side state: "
         << bytes_total << " bytes ("
         << bytes_total / 1024.0 << " KB, "
         << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;


         std::size_t bytes_XEDB_xmap = estimate_XEDB_xmap_bytes(hdxt_client);

          cout << "XEDB XSet (AUHMEServerHandler::xmap): "
         << bytes_XEDB_xmap << " bytes ("
         << bytes_XEDB_xmap / 1024.0 << " KB, "
         << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    // // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // for (int i = 0; i < del_size; ++i) {
    // //     client.update(DEL, "alice", i, i);
    // //     client.update(DEL, "bob", i, i);
    // // }
    // // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // cout << (float) (end - start) / 2 / (float) del_size << " us per deletion" << endl;

    // // search the database, two conjunctive search
  
    // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // vector<int> two_conjunctive_results = hdxt_client.search(2, "alice", "bob");
    // // cout << "result for two conj search ";
    // // for (int ind : two_conjunctive_results) {
    // //   cout << ind << " ";
    // // }
    // //  cout << endl;
    // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // cout << "HDXT Two-Keyword Conjunctive Search Time: " << (float)(end - start) / 1000 << " ms" << endl;
    
    // // search the database, multi-keyword conjunctive search
    // for (int i = 0; i < no_xterm; i++) {
    
    //   start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    //   vector<int> multi_conjunctive_results = hdxt_client.search(i + 2, "alice", "bob");
    //   cout << "result for conj search ";
    //   for (int ind : multi_conjunctive_results) {
    //     cout << ind << " ";
    //   }
    //    cout << endl;
    //   end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    //   cout << "HDXT Multi-Keyword Conjunctive Search Time (q = " + to_string(i + 2) + "): " << (float)(end - start) / 1000 << " ms" << endl;

    // }

    return 0;
}