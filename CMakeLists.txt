cmake_minimum_required(VERSION 3.20)

project(MiniRedis
    VERSION 1.1
    LANGUAGES CXX
)

enable_testing()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to an optimised build for single-config generators.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# The tests use assert(), so keep assertions enabled in Release builds too.
foreach(flags_var CMAKE_CXX_FLAGS_RELEASE CMAKE_CXX_FLAGS_RELWITHDEBINFO CMAKE_CXX_FLAGS_MINSIZEREL)
    string(REPLACE "/DNDEBUG" "" ${flags_var} "${${flags_var}}")
    string(REPLACE "-DNDEBUG" "" ${flags_var} "${${flags_var}}")
endforeach()

find_package(Threads REQUIRED)

function(miniredis_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# ============================================================
# Core library: protocol, commands, storage, persistence, network
# ============================================================

add_library(miniredis_core STATIC
    src/protocol/RespValue.cpp
    src/protocol/RespSerializer.cpp
    src/protocol/RespParser.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/persistence/AofManager.cpp
    src/network/ClientSession.cpp
    src/network/TcpServer.cpp
)

target_include_directories(miniredis_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(miniredis_core PUBLIC Threads::Threads)

if(WIN32)
    target_link_libraries(miniredis_core PUBLIC ws2_32)
endif()

miniredis_warnings(miniredis_core)

# ============================================================
# Server
# ============================================================

add_executable(miniredis src/main.cpp)
target_link_libraries(miniredis PRIVATE miniredis_core)
miniredis_warnings(miniredis)

# ============================================================
# Benchmark (load generator)
# ============================================================

add_executable(miniredis_benchmark tests/benchmark.cpp)
target_link_libraries(miniredis_benchmark PRIVATE miniredis_core)
miniredis_warnings(miniredis_benchmark)

# ============================================================
# Tests (registered with CTest)
# ============================================================

set(MINIREDIS_TESTS
    resp_serializer_test
    resp_parser_test
    key_value_store_test
    command_handler_test
    increment_command_test
    atomic_increment_test
    ttl_test
    ttl_sweep_test
    store_concurrency_test
    hash_command_test
    list_command_test
    aof_manager_test
    server_test
)

foreach(test_name IN LISTS MINIREDIS_TESTS)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE miniredis_core)
    miniredis_warnings(${test_name})
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES TIMEOUT 120)
endforeach()

# AOF recovery check (built, run manually).
add_executable(aof_recovery_test tests/aof_recovery_test.cpp)
target_link_libraries(aof_recovery_test PRIVATE miniredis_core)

# ============================================================
# Manual Winsock clients (need a running server; not run by CTest)
# ============================================================

if(WIN32)
    foreach(client_name IN ITEMS shared_state_test concurrency_test shutdown_test_client)
        add_executable(${client_name} tests/${client_name}.cpp)
        target_link_libraries(${client_name} PRIVATE miniredis_core)
    endforeach()

    add_executable(tcp_test_client tests/tcp_client.cpp)
    target_link_libraries(tcp_test_client PRIVATE miniredis_core)
endif()
