cmake_minimum_required(VERSION 3.17)
project(SDSSE)

set(CMAKE_CXX_STANDARD 14)

FIND_PACKAGE(OpenSSL REQUIRED)

# load header
INCLUDE_DIRECTORIES(. BF BF/Hash Aura Aura/GGM Util Util/PBC AUHME S2PE)

# add link directory for pbc
LINK_DIRECTORIES(Util/PBC)

ADD_LIBRARY(PBC STATIC
       Util/PBC/G.cc
       Util/PBC/G1.cc
       Util/PBC/G2.cc
       Util/PBC/GT.cc
       Util/PBC/Pairing.cc
       Util/PBC/PPPairing.cc
       Util/PBC/Zr.cc)

add_library(p2prf_private
       P2PRF/GGM/GGM.cpp
       P2PRF/Core/P2PRF.cpp
   )

target_include_directories(p2prf_private PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(p2prf_private PUBLIC OpenSSL::Crypto)


#TARGET_LINK_LIBRARIES(PBC -lgmp -lpbc)

# set executable outputs
#ADD_EXECUTABLE(AESTest Test/AESTest.cpp Util/CommonUtil.c)
#ADD_EXECUTABLE(BloomFilterTest Test/BloomFilterTest.cpp BF/Hash/SpookyV2.cpp BF/BloomFilter.cpp)
#ADD_EXECUTABLE(GGMTest Test/GGMTest.cpp GGM/GGMTree.cpp Util/CommonUtil.c)
#ADD_EXECUTABLE(SSETest Test/SSETest.cpp Core/SSEClientHandler.cpp Core/SSEServerHandler.cpp GGM/GGMTree.cpp BF/Hash/SpookyV2.cpp BF/BloomFilter.cpp Util/CommonUtil.c)
add_executable(DSSE DSSE.cpp Core/HDXTClient.cpp Core/DSSEClient.cpp Aura/GGM/GGMTree.cpp BF/Hash/SpookyV2.cpp BF/BloomFilter.cpp Aura/SSEClientHandler.cpp Aura/SSEServerHandler.cpp Util/CommonUtil.c AUHME/AUHMEClientHandler.cpp AUHME/AUHMEServerHandler.cpp S2PE/S2PEClientHandler.cpp S2PE/S2PEServerHandler.cpp)
add_executable(HDXT HDXT.cpp Core/HDXTClient.cpp Core/DSSEClient.cpp Aura/GGM/GGMTree.cpp BF/Hash/SpookyV2.cpp BF/BloomFilter.cpp Aura/SSEClientHandler.cpp Aura/SSEServerHandler.cpp Util/CommonUtil.c AUHME/AUHMEClientHandler.cpp AUHME/AUHMEServerHandler.cpp S2PE/S2PEClientHandler.cpp S2PE/S2PEServerHandler.cpp)

#add_executable(SDSSECQS SDSSECQS.cpp Core/SDSSECQSClient.cpp GGM/GGMTree.cpp BF/Hash/SpookyV2.cpp BF/BloomFilter.cpp Util/CommonUtil.c  Core/SSEClientHandler.cpp Core/SSEServerHandler.cpp)

# link
#TARGET_LINK_LIBRARIES(AESTest OpenSSL::Crypto)
#TARGET_LINK_LIBRARIES(GGMTest OpenSSL::Crypto)
#TARGET_LINK_LIBRARIES(SSETest OpenSSL::Crypto)
#TARGET_LINK_LIBRARIES(SDSSECQ OpenSSL::Crypto PBC)
#TARGET_LINK_LIBRARIES(SDSSECQS OpenSSL::Crypto PBC)
TARGET_LINK_LIBRARIES(DSSE OpenSSL::Crypto PBC p2prf_private)
TARGET_LINK_LIBRARIES(HDXT OpenSSL::Crypto PBC p2prf_private)
