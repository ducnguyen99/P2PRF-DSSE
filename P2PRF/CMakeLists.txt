cmake_minimum_required(VERSION 3.12)
project(P2PRF_Private LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)

add_library(p2prf_private
    GGM/GGM.cpp
    Core/P2PRF.cpp
)
target_include_directories(p2prf_private PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(p2prf_private PUBLIC OpenSSL::Crypto)

add_executable(p2prf_demo
    main.cpp
)
target_link_libraries(p2prf_demo PRIVATE p2prf_private)
