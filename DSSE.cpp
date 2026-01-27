#include <chrono>

#include "Core/HDXTClient.h"
#include "P2PRF/Core/P2PRF.h"
#include "Core/DSSEClient.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <algorithm>

using namespace chrono;
// ---- Helper functions to estimate storage -----------------------------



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
// simple trim helper (optional but nice)
static inline void trim(string &s) {
    // left trim
    s.erase(s.begin(), find_if(s.begin(), s.end(),
                               [](unsigned char ch) { return !std::isspace(ch); }));
    // right trim
    s.erase(find_if(s.rbegin(), s.rend(),
                    [](unsigned char ch) { return !std::isspace(ch); }).base(),
            s.end());
}

int main(int argc, char *argv[]) {
  cout << "Testing construction time" << endl;


  if (argc != 5)
  {
    cout << "Incorrect Arguments" << endl;
    cout << "The program needs to be run with ./SDSSECQS [w1 size] [w2 size] [Deletion Size]" << endl;
    return -1;
  }

   const char *filename = "enwiki_index0.csv";

    // Open file
    ifstream infile(filename);
    if (!infile.is_open()) {
        cerr << "Error: cannot open file " << filename << endl;
        return -1;
    }

    DSSEClient client_1(1, 0);
    int cnt1 = 1000;

    long long start1 = duration_cast<microseconds>(
            system_clock::now().time_since_epoch()).count();
long long end1 = duration_cast<microseconds>(
            system_clock::now().time_since_epoch()).count();
long long total = 0;
string line;
while (std::getline(infile, line))
{
  if (line.empty())
    continue;

  stringstream ss(line);
  string token;

  // First token: document ID
  if (!std::getline(ss, token, ','))
  {
    continue; // malformed line
  }
  trim(token);
  if (token.empty())
    continue;

  int doc_id = stoi(token);

  // Remaining tokens: keywords
  while (std::getline(ss, token, ','))
  {
    trim(token);
    if (token.empty())
      continue;
    start1 = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // token is a keyword like "discussion", "gas price", "meeting", ...
    client_1.update(INS, token, doc_id, cnt1);
    end1 = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();

    total = total + (end1 - start1);
  }
    }

    

    infile.close(); 

    cout << "S2PE insert: " << (float)(total) / 1000.0f << " ms" << endl;


    std::size_t bytes_CT      = estimate_CT_bytes(client_1);
    std::size_t bytes_XEDB_CT = estimate_XEDB_CT_bytes(client_1);
    std::size_t bytes_total   = bytes_CT + bytes_XEDB_CT;

    // cout << "\n=== Client State Storage (Approximate) ===" << endl;
    // cout << "CT (unordered_map<string,int>): "
    //      << bytes_CT << " bytes ("
    //      << bytes_CT / 1024.0 << " KB)" << endl;

    // cout << "XEDB_CT (unordered_map<int,state>): "
    //      << bytes_XEDB_CT << " bytes ("
    //      << bytes_XEDB_CT / 1024.0 << " KB)" << endl;

    cout << "Total client-side state: "
         << bytes_total << " bytes ("
         << bytes_total / 1024.0 << " KB, "
         << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;


        
  std::size_t bytes_XEDB_server = estimate_XEDB_server_bytes(client_1);

  cout << "Total server-side (XEDB): "
      << bytes_XEDB_server << " bytes ("
      << bytes_XEDB_server / 1024.0 << " KB, "
      << bytes_XEDB_server / (1024.0 * 1024.0) << " MB)" << endl;

    int w1_size = atoi(argv[1]);
    int xterm_size = atoi(argv[2]);
    int no_xterm = atoi(argv[3]);
    int del_size = atoi(argv[4]);

    // DSSEClient client_1(1, del_size);
    // int cnt = 1000;
    // auto start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // for (int i = 0; i < w1_size; i++) {
    //   client_1.update(INS, "alice", i, cnt);
    // }

    // for (int i = 0; i < no_xterm; i++) {
    //     //       int xterm_cnt = i % no_xterm;
    //     // string xterm = "bob" + to_string(xterm_cnt);
    //   string xterm = "bob" + to_string(i);
    //   client_1.update(INS, xterm, i, cnt);

    // }
    // auto end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // cout << "S2PE insert: " << (float) (end - start) / 1000 << " ms" << endl;

            // ----------------- STORAGE MEASUREMENT (AFTER INSERTION) -----------------

    // std::size_t bytes_CT      = estimate_CT_bytes(client_1);
    // std::size_t bytes_XEDB_CT = estimate_XEDB_CT_bytes(client_1);
    // std::size_t bytes_total   = bytes_CT + bytes_XEDB_CT;

    // cout << "\n=== Client State Storage (Approximate) ===" << endl;
    // cout << "CT (unordered_map<string,int>): "
    //      << bytes_CT << " bytes ("
    //      << bytes_CT / 1024.0 << " KB)" << endl;

    // cout << "XEDB_CT (unordered_map<int,state>): "
    //      << bytes_XEDB_CT << " bytes ("
    //      << bytes_XEDB_CT / 1024.0 << " KB)" << endl;

  //   cout << "Total client-side state: "
  //        << bytes_total << " bytes ("
  //        << bytes_total / 1024.0 << " KB, "
  //        << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;


        
  // std::size_t bytes_XEDB_server = estimate_XEDB_server_bytes(client_1);

  // cout << "Total server-side (XEDB): "
  //     << bytes_XEDB_server << " bytes ("
  //     << bytes_XEDB_server / 1024.0 << " KB, "
  //     << bytes_XEDB_server / (1024.0 * 1024.0) << " MB)" << endl;
    
    DSSEClient client(1, del_size);
    int cnt = 1000;
    auto start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    for (int i = 0; i < w1_size; i++) {
      client.update(INS, "alice", i, cnt);
    }

    for (int i = 0; i < no_xterm; i++) {
      string xterm = "bob" + to_string(i);

      for (int j = 0; j < xterm_size; j++)
      {
        client.update(INS, xterm, j, cnt);
      }
    }
    // client.XEDB->server->debug_dump();
    auto end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
  //   cout << "S2PE insert: " << (float) (end - start) / 1000 << " ms" << endl;

  //       // ----------------- STORAGE MEASUREMENT (AFTER INSERTION) -----------------

  //      std::size_t bytes_CT      = estimate_CT_bytes(client);
  //   std::size_t bytes_XEDB_CT = estimate_XEDB_CT_bytes(client);
  //   std::size_t bytes_total   = bytes_CT + bytes_XEDB_CT;


  //   cout << "Total client-side state: "
  //        << bytes_total << " bytes ("
  //        << bytes_total / 1024.0 << " KB, "
  //        << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;


        
  // std::size_t bytes_XEDB_server = estimate_XEDB_server_bytes(client);

  // cout << "Total server-side (XEDB): "
  //     << bytes_XEDB_server << " bytes ("
  //     << bytes_XEDB_server / 1024.0 << " KB, "
  //     << bytes_XEDB_server / (1024.0 * 1024.0) << " MB)" << endl;




    // // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // for (int i = 0; i < del_size; ++i) {
    // //     client.update(DEL, "alice", i, i);
    // //     client.update(DEL, "bob", i, i);
    // // }
    // // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // cout << (float) (end - start) / 2 / (float) del_size << " us per deletion" << endl;

    // search the database, two conjunctive search
  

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