# MiniRedis

[![CI](https://github.com/RupavathAravind/MiniRedis/actions/workflows/ci.yml/badge.svg)](https://github.com/RupavathAravind/MiniRedis/actions/workflows/ci.yml)

A Redis-compatible in-memory key-value store written from scratch in C++20. It speaks the RESP protocol over TCP, so it can be used with `redis-cli` and other Redis clients.

## Implemented Features

- **Networking:** TCP server on port 6379 (Winsock), one thread per client, graceful shutdown on Ctrl+C that closes all client sockets and joins threads
- **Protocol:** RESP parser (handles partial/incomplete input) and RESP serializer
- **Strings:** `PING`, `SET`, `GET`, `DEL`, `EXISTS`, `INCR`, `DECR`
- **Expiration:** `EXPIRE`, `TTL` with lazy expiration (expired keys are removed when they are accessed)
- **Hashes:** `HSET`, `HGET`, `HDEL`, `HEXISTS`, `HGETALL`, `HLEN`
- **Lists:** `LPUSH`, `RPUSH`, `LPOP`, `RPOP`, `LRANGE`, `LLEN`
- **Sets:** `SADD`, `SREM`, `SISMEMBER`, `SMEMBERS`, `SCARD`
- **Persistence:** append-only file (AOF); write commands are logged and replayed on startup to rebuild the dataset
- **Thread safety:** shared store protected by a mutex, with atomic `INCR`/`DECR`
- **Tests:** unit and integration tests for the parser, serializer, store, command handler, TTL, hashes, lists and AOF, run with CTest
- **CI:** GitHub Actions builds the project and runs the test suite on every push

## Roadmap

- [ ] Active TTL expiration (periodic background sweep in addition to lazy expiration)
- [ ] Bounded thread pool or event loop instead of thread-per-client
- [ ] Finer-grained locking (`std::shared_mutex` / striped locks)
- [ ] AOF rewrite/compaction
- [ ] Linux/macOS support (POSIX sockets)
- [ ] Pipelining, transactions (`MULTI`/`EXEC`) and Pub/Sub
- [ ] Published throughput and latency benchmarks

## Build

Requirements: Windows, CMake 3.20+, a C++20 compiler (MSVC or MinGW).

```bash
cmake -S . -B build
cmake --build build --config Release
```

## Run

```bash
build/Release/miniredis.exe
```

The server listens on port 6379. Connect with any Redis client:

```bash
redis-cli -p 6379
SET name aravind
GET name
EXPIRE name 30
TTL name
```

## Test

```bash
ctest --test-dir build -C Release --output-on-failure
```

## Project Structure

```
include/   headers (network, protocol, command, storage, persistence)
src/       implementation
tests/     unit and integration tests
```

## Tech Stack

C++20, CMake, CTest, GitHub Actions, Winsock (TCP/IP), RESP
