# MiniRedis

[![CI](https://github.com/RupavathAravind/MiniRedis/actions/workflows/ci.yml/badge.svg)](https://github.com/RupavathAravind/MiniRedis/actions/workflows/ci.yml)

A Redis-compatible in-memory key-value store written from scratch in C++20. It speaks the RESP protocol over TCP, so it works with `redis-cli` and other Redis clients, and it builds on both Linux and Windows.

## Implemented Features

- **Networking:** a fixed pool of worker threads (one per CPU core). The main thread accepts clients and hands them out round robin; each worker runs its own `poll()` / `WSAPoll()` event loop over the clients it owns. Thread count stays bounded however many clients connect, and each client's commands are processed in order.
- **Pipelining:** several commands sent in one write are all executed and answered in a single reply.
- **Portability:** a small socket layer (`include/network/Socket.h`) covers Winsock and POSIX sockets.
- **Protocol:** RESP parser (handles partial input) and RESP serializer.
- **Strings:** `PING`, `SET`, `GET`, `DEL`, `EXISTS`, `INCR`, `DECR`
- **Hashes:** `HSET`, `HGET`, `HDEL`, `HEXISTS`, `HGETALL`, `HLEN`
- **Lists:** `LPUSH`, `RPUSH`, `LPOP`, `RPOP`, `LRANGE`, `LLEN`
- **Sets:** `SADD`, `SREM`, `SISMEMBER`, `SMEMBERS`, `SCARD`
- **Expiration:** `EXPIRE` and `TTL`. Expired keys are hidden immediately (lazy expiration) and removed by a background sweep once per second (active expiration).
- **Concurrency:** reads take a shared lock and run in parallel; writes take an exclusive lock. A gate mutex keeps the lock writer-fair, so heavy read traffic cannot starve writes.
- **Persistence:** append-only file (AOF). Write commands are appended as they run and replayed on startup to rebuild the dataset.
- **Graceful shutdown:** Ctrl+C (or SIGTERM on Linux) stops accepting clients, closes connections and joins all threads.
- **Tests:** 13 CTest suites, including a 64-client server integration test, a multi-threaded store stress test and AOF replay after restart. CI runs them on Windows and Linux on every push.

## Benchmark

`miniredis_benchmark` opens N client connections, then each client sends 2,000 requests one at a time and waits for every reply (no pipelining), with 16-byte values. Numbers below are from [CI run #6](https://github.com/RupavathAravind/MiniRedis/actions/runs/48534523824) on GitHub-hosted runners, with the server and the load generator sharing the same machine, so treat them as indicative.

**Linux (ubuntu-latest)**

| Clients | Command | Ops/sec | p50 (ms) | p95 (ms) | p99 (ms) |
|--------:|---------|--------:|---------:|---------:|---------:|
| 50 | SET | 222,580 | 0.162 | 0.453 | 0.793 |
| 50 | GET | 289,085 | 0.094 | 0.319 | 0.544 |
| 100 | SET | 218,019 | 0.390 | 0.785 | 1.252 |
| 100 | GET | 269,703 | 0.207 | 0.700 | 1.160 |
| 200 | SET | 210,755 | 0.854 | 1.367 | 1.966 |
| 200 | GET | 279,980 | 0.502 | 1.227 | 1.874 |

**Windows (windows-latest)**

| Clients | Command | Ops/sec | p50 (ms) | p95 (ms) | p99 (ms) |
|--------:|---------|--------:|---------:|---------:|---------:|
| 50 | SET | 31,072 | 1.511 | 2.329 | 3.382 |
| 50 | GET | 66,814 | 0.676 | 0.951 | 1.330 |
| 100 | SET | 30,239 | 3.189 | 4.085 | 6.377 |
| 100 | GET | 66,790 | 1.378 | 1.744 | 2.615 |
| 200 | SET | 29,636 | 6.522 | 7.692 | 10.990 |
| 200 | GET | 66,392 | 2.803 | 3.261 | 4.537 |

SET is slower than GET because every write is appended and flushed to the AOF. Every CI run repeats the benchmark and shows the results in the job summary.

Run it yourself:

```bash
./build/miniredis 6390 &
./build/miniredis_benchmark 127.0.0.1 6390 2000 50 100 200
```

## Roadmap

- [ ] `epoll` / IOCP back-ends and a wake-up pipe instead of the short poll timeout
- [ ] AOF rewrite/compaction and configurable fsync policy
- [ ] `EXPIRE` for lists and sets
- [ ] Transactions (`MULTI`/`EXEC`) and Pub/Sub

## Build

Requirements: CMake 3.20+ and a C++20 compiler (GCC, Clang or MSVC).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Run

```bash
# Linux / macOS
./build/miniredis [port] [worker_threads]

# Windows
build\Release\miniredis.exe [port] [worker_threads]
```

The default port is 6379 and the default worker count is the number of CPU cores. Connect with any Redis client:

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
tests/     unit tests, integration test and the benchmark tool
```

## Tech Stack

C++20, CMake, CTest, GitHub Actions, TCP sockets (POSIX and Winsock), poll/WSAPoll, RESP
