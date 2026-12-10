#pragma once

#include "network/Socket.h"
#include "persistence/AofManager.h"
#include "storage/KeyValueStore.h"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Multi-threaded TCP server.
//
// Threading model: the calling thread accepts connections and hands each
// one to a fixed pool of worker threads (round robin). Every worker runs
// its own poll() event loop over the clients it owns, so the number of
// threads stays bounded no matter how many clients connect, and commands
// from one client are always handled in order by the same worker.
// A background thread removes expired keys once per second.
class TcpServer {
public:
    // workerCount = 0 picks one worker per hardware thread.
    explicit TcpServer(
        int port,
        std::size_t workerCount = 0,
        std::string aofFilename = "appendonly.aof"
    );

    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    // Runs the server until stop() is called (or Ctrl+C). Returns false if
    // the server could not start.
    bool start();

    // Asks a running server to shut down. Safe to call from any thread.
    void stop();

    // True once the server is listening and accepting clients.
    bool isReady() const;

private:
    struct Worker {
        std::thread thread;

        std::mutex pendingMutex;
        std::condition_variable pendingReady;
        std::vector<socket_t> pending;
    };

    void recoverFromAof();
    void workerLoop(Worker& worker);
    void sweeperLoop();

    int port_;
    std::size_t workerCount_;

    KeyValueStore store_;
    AofManager aof_;

    std::atomic<bool> running_{false};
    std::atomic<bool> ready_{false};
    std::atomic<socket_t> listenSocket_{kInvalidSocket};

    std::vector<std::unique_ptr<Worker>> workers_;
    std::thread sweeper_;

    std::mutex sweeperMutex_;
    std::condition_variable sweeperWake_;
};
