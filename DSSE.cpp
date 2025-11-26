#include <chrono>

#include "Core/HDXTClient.h"
#include "P2PRF/Core/P2PRF.h"
#include "Core/DSSEClient.h"

using namespace chrono;
// ---- Helper functions to estimate storage -----------------------------

// Estimate memory used by S2PEClientHandler (client-side only)
static std::size_t estimate_XEDB_handler_bytes(const DSSEClient &client) {
    std::size_t bytes = 0;

    // The handler object itself
    bytes += sizeof(*client.XEDB);

    // AES keys + IV (4 * 16 bytes + 16 bytes)
    bytes += 16 * 4;  // key1, key2, key3, iv

    // pointer to server object already counted above
    // (we do NOT include server-side storage here)

    return bytes;
}


// Estimate storage for XEDB server-side XSet: xmap
static std::size_t estimate_XEDB_server_bytes(const DSSEClient &client) {
    if (!client.XEDB) return 0;

    // Access the server through the client handler.
    // Make sure S2PEClientHandler has a public `server` pointer or a getter.
    S2PEServerHandler *server = client.XEDB->server;  // or client.XEDB->get_server();
    if (!server) return 0;

    std::size_t bytes = 0;

    // Container object itself
    bytes += sizeof(server->xmap);

    for (const auto &outer : server->xmap) {
        // outer.first  = label (std::string)
        // outer.second = unordered_map<string,string>

        // dynamic storage of label string
        bytes += outer.first.capacity();  // chars

        // inner unordered_map<string,string> object
        bytes += sizeof(outer.second);

        for (const auto &inner : outer.second) {
            // inner.first  = h_index string
            // inner.second = value string

            bytes += sizeof(inner);                     // pair<string,string>
            bytes += inner.first.capacity();            // chars of h_index
            bytes += inner.second.capacity();           // chars of value
        }
    }

    return bytes;
}




// Rough estimate for one state object
static std::size_t estimate_state_bytes(const state &s) {
    std::size_t bytes = 0;

    // base struct (cnt + vector objects themselves)
    bytes += sizeof(s);

    // dynamic storage of the vectors
    bytes += s.list.capacity() * sizeof(decltype(s.list)::value_type);
    bytes += s.seed.capacity() * sizeof(decltype(s.seed)::value_type);

    return bytes;
}

// Estimate storage for CT: unordered_map<string, int>
static std::size_t estimate_CT_bytes(const DSSEClient &client) {
    std::size_t bytes = 0;

    // container overhead
    bytes += sizeof(client.CT);

    for (const auto &kv : client.CT) {
        // pair object (key + value bookkeeping)
        bytes += sizeof(kv);

        // dynamic storage behind the string key
        bytes += kv.first.capacity() * sizeof(char);
        // int value lives inside the pair already (no extra dynamic memory)
    }

    return bytes;
}

// Estimate storage for XEDB_CT: unordered_map<int, state>
static std::size_t estimate_XEDB_CT_bytes(const DSSEClient &client) {
    std::size_t bytes = 0;

    // container overhead
    bytes += sizeof(client.XEDB_CT);

    for (const auto &kv : client.XEDB_CT) {
        // key (int) + state object
        bytes += sizeof(kv);

        // dynamic storage inside state (vectors)
        bytes += estimate_state_bytes(kv.second);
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

    
    DSSEClient client(1, del_size);
    int cnt = 1000;
    auto start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    for (int i = 0; i < w1_size; i++) {
      client.update(INS, "alice", i, cnt);
    }


    for (int i = 0; i < no_xterm; i++) {
      string xterm = "bob" + to_string(i);
      for (int i = 0; i < xterm_size; i++)
      {
        client.update(INS, xterm, i, cnt);
      }
    }
    // client.XEDB->server->debug_dump();
    auto end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    cout << "S2PE insert: " << (float) (end - start) / 1000 << " ms" << endl;

        // ----------------- STORAGE MEASUREMENT (AFTER INSERTION) -----------------

    std::size_t bytes_CT      = estimate_CT_bytes(client);
    std::size_t bytes_XEDB_CT = estimate_XEDB_CT_bytes(client);
    std::size_t bytes_total   = bytes_CT + bytes_XEDB_CT;

    cout << "\n=== Client State Storage (Approximate) ===" << endl;
    cout << "CT (unordered_map<string,int>): "
         << bytes_CT << " bytes ("
         << bytes_CT / 1024.0 << " KB)" << endl;

    cout << "XEDB_CT (unordered_map<int,state>): "
         << bytes_XEDB_CT << " bytes ("
         << bytes_XEDB_CT / 1024.0 << " KB)" << endl;

    cout << "Total client-side state: "
         << bytes_total << " bytes ("
         << bytes_total / 1024.0 << " KB, "
         << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;


         
  std::size_t bytes_XEDB_client = estimate_XEDB_handler_bytes(client);
  std::size_t bytes_XEDB_server = estimate_XEDB_server_bytes(client);

  cout << "XEDB Client Handler: "
      << bytes_XEDB_client << " bytes ("
      << bytes_XEDB_client / 1024.0 << " KB)" << endl;

  cout << "XEDB Server XSet Storage: "
      << bytes_XEDB_server << " bytes ("
      << bytes_XEDB_server / 1024.0 << " KB, "
      << bytes_XEDB_server / (1024.0 * 1024.0) << " MB)" << endl;




    // // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // for (int i = 0; i < del_size; ++i) {
    // //     client.update(DEL, "alice", i, i);
    // //     client.update(DEL, "bob", i, i);
    // // }
    // // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // cout << (float) (end - start) / 2 / (float) del_size << " us per deletion" << endl;

    // // search the database, two conjunctive search
  

    // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // vector<int> two_conjunctive_results = client.search(2, "alice", "bob");
    // // cout << "result for two conj search ";
    // // for (int ind : two_conjunctive_results) {
    // //   cout << ind << " ";
    // // }
    // //  cout << endl;
    // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // cout << "S2PE Two-Keyword Conjunctive Search Time: " << (float)(end - start) / 1000 << " ms" << endl;


    // search the database, multi-keyword conjunctive search
    for (int i = 0; i < no_xterm; i++) {
    
      start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
      vector<int> multi_conjunctive_results = client.search(i + 2, "alice", "bob");
      cout << "result for conj search ";
      for (int ind : multi_conjunctive_results) {
        cout << ind << " ";
      }
       cout << endl;
      end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
      cout << "S2PE Multi-Keyword Conjunctive Search Time (q = " + to_string(i + 2) + "): " << (float)(end - start) / 1000 << " ms" << endl;

    }

      return 0;
}