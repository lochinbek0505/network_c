cmake_minimum_required(VERSION 4.1)
project(jacob_network C)

set(CMAKE_C_STANDARD 99)

if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/openssl@3" "/opt/homebrew")
endif()
find_package(OpenSSL REQUIRED)

add_executable(jacob_network
        webclient.c
        webserver.cpp)

target_include_directories(jacob_network PRIVATE ${OPENSSL_INCLUDE_DIR})
target_link_libraries(jacob_network PRIVATE OpenSSL::SSL OpenSSL::Crypto)