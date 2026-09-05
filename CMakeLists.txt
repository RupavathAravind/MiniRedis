cmake_minimum_required(VERSION 3.20)

project(MiniRedis
    VERSION 1.0
    LANGUAGES CXX
)

enable_testing()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# ============================================================
# MiniRedis Server
# ============================================================

add_executable(miniredis
    src/main.cpp
    src/network/TcpServer.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespSerializer.cpp
    src/protocol/RespParser.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/network/ClientSession.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(miniredis
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(miniredis PRIVATE /W4)
else()
    target_compile_options(miniredis PRIVATE -Wall -Wextra -Wpedantic)
endif()


# ============================================================
# TCP Test Client
# ============================================================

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


# ============================================================
# RESP Serializer Tests
# ============================================================

add_executable(resp_serializer_test
    tests/resp_serializer_test.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespSerializer.cpp
)

target_include_directories(resp_serializer_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(resp_serializer_test PRIVATE /W4)
else()
    target_compile_options(resp_serializer_test PRIVATE -Wall -Wextra -Wpedantic)
endif()


# ============================================================
# RESP Parser Tests
# ============================================================

add_executable(resp_parser_test
    tests/resp_parser_test.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespParser.cpp
)

target_include_directories(resp_parser_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(resp_parser_test PRIVATE /W4)
else()
    target_compile_options(resp_parser_test PRIVATE -Wall -Wextra -Wpedantic)
endif()


# ============================================================
# Key-Value Store Tests
# ============================================================

add_executable(key_value_store_test
    tests/key_value_store_test.cpp
    src/storage/KeyValueStore.cpp
)

target_include_directories(key_value_store_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(key_value_store_test PRIVATE /W4)
else()
    target_compile_options(key_value_store_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================
# Command Handler Tests
# ============================================================

add_executable(command_handler_test
    tests/command_handler_test.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/protocol/RespValue.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(command_handler_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(command_handler_test PRIVATE /W4)
else()
    target_compile_options(command_handler_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================
# Shared State Integration Test
# ============================================================

add_executable(shared_state_test
    tests/shared_state_test.cpp
)

target_include_directories(shared_state_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(shared_state_test PRIVATE /W4)
else()
    target_compile_options(shared_state_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================================
# Concurrency Stress Test
# ============================================================

add_executable(concurrency_test
    tests/concurrency_test.cpp
)

if(MSVC)
    target_compile_options(concurrency_test PRIVATE /W4)
else()
    target_compile_options(concurrency_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(shutdown_test_client
    tests/shutdown_test_client.cpp
)

if(MSVC)
    target_compile_options(shutdown_test_client PRIVATE /W4)
else()
    target_compile_options(shutdown_test_client PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(increment_command_test
    tests/increment_command_test.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/protocol/RespValue.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(increment_command_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(increment_command_test PRIVATE /W4)
else()
    target_compile_options(increment_command_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(atomic_increment_test
    tests/atomic_increment_test.cpp
    src/storage/KeyValueStore.cpp
)

target_include_directories(atomic_increment_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(atomic_increment_test PRIVATE /W4)
else()
    target_compile_options(atomic_increment_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(ttl_test
    tests/ttl_test.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespParser.cpp
    src/protocol/RespSerializer.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(ttl_test
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(ttl_test PRIVATE /W4)
else()
    target_compile_options(ttl_test PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(hash_command_test
    tests/hash_command_test.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespParser.cpp
    src/protocol/RespSerializer.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(hash_command_test
    PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

add_executable(
    list_command_test
    tests/list_command_test.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespParser.cpp
    src/protocol/RespSerializer.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(
    list_command_test
    PRIVATE
    include
)

add_executable(
    aof_manager_test
    tests/aof_manager_test.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(
    aof_manager_test
    PRIVATE
    include
)

add_executable(
    aof_recovery_test
    tests/aof_recovery_test.cpp
    src/command/CommandHandler.cpp
    src/storage/KeyValueStore.cpp
    src/protocol/RespValue.cpp
    src/protocol/RespParser.cpp
    src/protocol/RespSerializer.cpp
    src/persistence/AofManager.cpp
)

target_include_directories(
    aof_recovery_test
    PRIVATE
    include
)

add_test(NAME resp_serializer_test
    COMMAND resp_serializer_test
)

add_test(NAME resp_parser_test
    COMMAND resp_parser_test
)

add_test(NAME key_value_store_test
    COMMAND key_value_store_test
)

add_test(NAME command_handler_test
    COMMAND command_handler_test
)

# add_test(NAME concurrency_test
#     COMMAND concurrency_test
# )

add_test(NAME increment_command_test
    COMMAND increment_command_test
)

add_test(NAME atomic_increment_test
    COMMAND atomic_increment_test
)

add_test(NAME ttl_test
    COMMAND ttl_test
)

add_test(NAME hash_command_test
    COMMAND hash_command_test
)

add_test(NAME list_command_test
    COMMAND list_command_test
)

add_test(NAME aof_manager_test
    COMMAND aof_manager_test
)