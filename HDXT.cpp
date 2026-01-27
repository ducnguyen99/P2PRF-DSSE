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

// Approximate memory usage of unordered_map<string,int> KW_LIST
// Approximate memory usage of unordered_map<string, vector<int>> KW_LIST
// Approximate memory usage of unordered_set<string> KW_LIST
static std::size_t estimate_KW_LIST_bytes(const HDXTClient &client) {
    std::size_t bytes = 0;

    // Container object itself
    bytes += sizeof(client.KW_LIST);

    for (const auto &key : client.KW_LIST) {
        // Node object inside unordered_set
        bytes += sizeof(key);   // std::string object

        // Dynamic storage for string characters
        bytes += key.capacity() * sizeof(char);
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

    const char *filename = "enwiki_index9.csv";

    // Open file
    ifstream infile(filename);
    if (!infile.is_open()) {
        cerr << "Error: cannot open file " << filename << endl;
        return -1;
    }

    HDXTClient hdxt_client_1(1, 0);
    int cnt1 = 1000;

    long long start1 = duration_cast<microseconds>(
            system_clock::now().time_since_epoch()).count();

    long long end1;
    auto total = 0;
    std::size_t bytes_XEDB_xmap = 0;
    std::size_t bytes_KW_LIST = 0;
    std::size_t bytes_CT = 0;
    std::size_t bytes_total = 0;
    string line;
    // while (std::getline(infile, line)) {
    //     if (line.empty())
    //         continue;

    //     stringstream ss(line);
    //     string token;

    //     // First token: document ID
    //     if (!std::getline(ss, token, ',')) {
    //         continue; // malformed line
    //     }
    //     trim(token);
    //     if (token.empty())
    //         continue;

    //     int doc_id = stoi(token);
    //     vector<string> kw;
    //     // Remaining tokens: keywords
    //     while (std::getline(ss, token, ',')) {
    //         trim(token);
    //         if (token.empty())
    //             continue;
    //         kw.emplace_back(token);
    //         start1 = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    //         hdxt_client_1.KW_LIST.insert(token);
    //         end1 = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    //         total = total + (end1 - start1);
    //         // token is a keyword like "discussion", "gas price", "meeting", ...
    //     }
        
    //     start1 = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    //     hdxt_client_1.update(INS, kw, doc_id, cnt1);
    //     end1 = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    //     total = total + (end1 - start1);

    //     // switch (doc_id) {
    //     //     case 1815:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_0 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_0 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index0: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 3525:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_1 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_1 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index1: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 5149:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_2 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_2 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index2: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 6669:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_3 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_3 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index3: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 8718:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_4 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_4 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index4: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 10486:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_5 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_5 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index5: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 11930:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_6 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_6 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index6: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 12657:
    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);
    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         break;

    //     //     case 13904:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_7 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_7 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index7: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 14251:
    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);
    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         break;

    //     //     case 15310:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_8 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_8 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index8: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;

    //     //     case 16389:
    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);
    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         break;

    //     //     case 16754:
    //     //         bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //     //         bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //     //         bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //     //         cout << "Total HDXT enron_index_9 client-side state: "
    //     //              << bytes_total << " bytes ("
    //     //              << bytes_total / 1024.0 << " KB, "
    //     //              << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //     //         bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //     //         cout << "Total HDXT enron_index_9 server-side(XEDB): "
    //     //              << bytes_XEDB_xmap << " bytes ("
    //     //              << bytes_XEDB_xmap / 1024.0 << " KB, "
    //     //              << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //     //         hdxt_client_1.XEDB->server->xmap.clear();
    //     //         cout << "HDXT insert enron_index9: " << (float)(total) / 1000.0f << " ms" << endl;
    //     //         break;
    //     // }

    //     switch (doc_id) {
    //         case 247:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_0 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_0 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index0: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 482:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_1 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_1 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index1: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 746:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_2 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_2 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index2: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 1020:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_3 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_3 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index3: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 1275:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_4 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_4 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index4: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 1534:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_5 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_5 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index5: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 1798:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_6 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_6 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index6: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 1901:
    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);
    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             break;

    //         case 2098:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_7 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_7 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index7: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 2205:
    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);
    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             break;

    //         case 2397:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_8 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_8 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index8: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;

    //         case 2439:
    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);
    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             break;

    //         case 2691:
    //             // bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client_1);
    //             // bytes_CT = estimate_CT_bytes(hdxt_client_1);
    //             // bytes_total = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client_1.cnt_xedb);

    //             // cout << "Total HDXT enwiki_index_9 client-side state: "
    //             //      << bytes_total << " bytes ("
    //             //      << bytes_total / 1024.0 << " KB, "
    //             //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;

    //             // bytes_XEDB_xmap += estimate_XEDB_xmap_bytes(hdxt_client_1);

    //             // cout << "Total HDXT enwiki_index_9 server-side(XEDB): "
    //             //      << bytes_XEDB_xmap << " bytes ("
    //             //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //             //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    //             hdxt_client_1.XEDB->server->xmap.clear();
    //             cout << "HDXT insert enwiki_index9: " << (float)(total) / 1000.0f << " ms" << endl;
    //             break;
    //     }

    // }

    // end1 = duration_cast<microseconds>(
    //         system_clock::now().time_since_epoch()).count();
    // infile.close(); // not strictly necessary, but explicit as you requested

    // cout << "HDXT insert: " << (float)(end1 - start1) / 1000.0f << " ms" << endl;

    // HDXTClient hdxt_client_1(1, del_size);
    

    // auto start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // int cnt = 1000;

    // for (int i = 0; i < w1_size; i++) {
    //   hdxt_client_1.KW_LIST["alice"].emplace_back(i);
    //   hdxt_client_1.update(INS, "alice", i, cnt);
    // }


    //   for (int i = 0; i < no_xterm; i++) {
    //     // int xterm_cnt = i % no_xterm;
    //     string xterm = "bob" + to_string(i);
    //     hdxt_client_1.KW_LIST[xterm].emplace_back(i);
    //     hdxt_client_1.update(INS, xterm, i, cnt);

    // }

    // auto end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();

    // cout << "HDXT insert: " << (float)(end - start) / 1000 << " ms" << endl;



    HDXTClient hdxt_client(1, del_size);
    

    auto start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    int cnt = 1000;

    for (int i = 0; i < w1_size; i++) {
      hdxt_client.KW_LIST.insert("alice");
      vector<string> upd_kw;
      for (int i = 0; i < no_xterm; i++) {
        string xterm = "bob" + to_string(i);
        hdxt_client.KW_LIST.insert(xterm);
        upd_kw.emplace_back(xterm);
      }


      upd_kw.emplace_back("alice");

      hdxt_client.update(INS, upd_kw, i, cnt);
    }

    for (int i = xterm_size - w1_size; i < xterm_size; i++) {
      vector<string> upd_kw;
      for (int i = 0; i < no_xterm; i++) {
        string xterm = "bob" + to_string(i);
        hdxt_client.KW_LIST.insert(xterm);
              upd_kw.emplace_back(xterm);
      }

      hdxt_client.update(INS, upd_kw, i, cnt);
    }


    

    auto end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();

    cout << "HDXT insert: " << (float)(end - start) / 1000 << " ms" << endl;
    


    // std::size_t bytes_KW_LIST = estimate_KW_LIST_bytes(hdxt_client);
    // std::size_t bytes_CT      = estimate_CT_bytes(hdxt_client);
    // std::size_t bytes_total   = bytes_KW_LIST + bytes_CT + sizeof(hdxt_client.cnt_xedb);

    // cout << "Total HDXT client-side state: "
    //      << bytes_total << " bytes ("
    //      << bytes_total / 1024.0 << " KB, "
    //      << bytes_total / (1024.0 * 1024.0) << " MB)" << endl << endl;


    //      std::size_t bytes_XEDB_xmap = estimate_XEDB_xmap_bytes(hdxt_client);

    //       cout << "Total HDXT server-side(XEDB): "
    //      << bytes_XEDB_xmap << " bytes ("
    //      << bytes_XEDB_xmap / 1024.0 << " KB, "
    //      << bytes_XEDB_xmap / (1024.0 * 1024.0) << " MB)" << endl;

    // // // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // // for (int i = 0; i < del_size; ++i) {
    // // //     client.update(DEL, "alice", i, i);
    // // //     client.update(DEL, "bob", i, i);
    // // // }
    // // // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // // // cout << (float) (end - start) / 2 / (float) del_size << " us per deletion" << endl;

    // search the database, two conjunctive search
  
    // start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // vector<int> two_conjunctive_results = hdxt_client.search(2, "alice", "bob");
    // // cout << "result for two conj search ";
    // // for (int ind : two_conjunctive_results) {
    // //   cout << ind << " ";
    // // }
    // //  cout << endl;
    // end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // cout << "HDXT Two-Keyword Conjunctive Search Time: " << (float)(end - start) / 1000 << " ms" << endl;
    
    // search the database, multi-keyword conjunctive search
    for (int i = 0; i < no_xterm; i++) {
    
      start = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
      vector<int> multi_conjunctive_results = hdxt_client.search(i + 2, "alice", "bob");
      cout << "result for conj search ";
      for (int ind : multi_conjunctive_results) {
        cout << ind << " ";
      }
       cout << endl;
      end = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
      cout << "HDXT Multi-Keyword Conjunctive Search Time (q = " + to_string(i + 2) + "): " << (float)(end - start) / 1000 << " ms" << endl;

    }

    return 0;
}