cmake_minimum_required(VERSION 3.20)

project(MiniRedis
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(miniredis
    src/main.cpp
    src/network/TcpServer.cpp
)

add_executable(tcp_test_client
    tests/tcp_client.cpp
)

target_include_directories(tcp_test_client
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(tcp_test_client PRIVATE /W4)
else()
    target_compile_options(tcp_test_client PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_include_directories(miniredis
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(miniredis PRIVATE /W4)
else()
    target_compile_options(miniredis PRIVATE -Wall -Wextra -Wpedantic)
endif()