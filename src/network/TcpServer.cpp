#include "network/TcpServer.h"

#include "command/CommandHandler.h"
#include "network/ClientSession.h"
#include "protocol/RespParser.h"
#include "protocol/RespValue.h"

#include <chrono>
#include <iostream>
#include <utility>

#ifndef _WIN32
#include <csignal>
#endif

namespace {

// The server that Ctrl+C should stop.
std::atomic<TcpServer*> activeServer{nullptr};

constexpr int kPollTimeoutMs = 10;
constexpr auto kSweepInterval = std::chrono::seconds(1);

#ifdef _WIN32

BOOL WINAPI consoleHandler(DWORD signal) {
    if (signal == CTRL_C_EVENT || signal == CTRL_BREAK_EVENT) {
        TcpServer* server = activeServer.load();

        if (server != nullptr) {
            server->stop();
        }

        return TRUE;
    }

    return FALSE;
}

void installShutdownHandler() {
    SetConsoleCtrlHandler(consoleHandler, TRUE);
}

void removeShutdownHandler() {
    SetConsoleCtrlHandler(consoleHandler, FALSE);
}

#else

// stop() only does an atomic store and shutdown(), both safe to call
// from a signal handler.
void signalHandler(int) {
    TcpServer* server = activeServer.load();

    if (server != nullptr) {
        server->stop();
    }
}

void installShutdownHandler() {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    std::signal(SIGPIPE, SIG_IGN);
}

void removeShutdownHandler() {
    std::signal(SIGINT, SIG_DFL);
    std::signal(SIGTERM, SIG_DFL);
}

#endif

socket_t createListeningSocket(int port) {
    socket_t listenSocket = ::socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (listenSocket == kInvalidSocket) {
        std::cerr
            << "Socket creation failed with error: "
            << lastSocketError()
            << std::endl;

        return kInvalidSocket;
    }

#ifndef _WIN32
    // Allow quick restarts on the same port.
    int reuse = 1;

    setsockopt(
        listenSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &reuse,
        sizeof(reuse)
    );
#endif

    sockaddr_in address{};

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<unsigned short>(port));

    if (::bind(
            listenSocket,
            reinterpret_cast<sockaddr*>(&address),
            sizeof(address)) != 0) {

        std::cerr
            << "Bind to port "
            << port
            << " failed with error: "
            << lastSocketError()
            << std::endl;

        closeSocket(listenSocket);

        return kInvalidSocket;
    }

    if (::listen(listenSocket, SOMAXCONN) != 0) {
        std::cerr
            << "Listen failed with error: "
            << lastSocketError()
            << std::endl;

        closeSocket(listenSocket);

        return kInvalidSocket;
    }

    return listenSocket;
}

} // namespace

TcpServer::TcpServer(
    int port,
    std::size_t workerCount,
    std::string aofFilename
)
    : port_(port),
      workerCount_(workerCount),
      aof_(aofFilename) {

    if (workerCount_ == 0) {
        workerCount_ = std::thread::hardware_concurrency();
    }

    if (workerCount_ == 0) {
        workerCount_ = 4;
    }
}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::isReady() const {
    return ready_.load();
}

void TcpServer::stop() {
    running_.store(false);

#ifdef _WIN32
    // Closing the listening socket makes the blocking accept() return.
    socket_t listenSocket = listenSocket_.exchange(kInvalidSocket);

    if (listenSocket != kInvalidSocket) {
        closeSocket(listenSocket);
    }
#else
    // shutdown() wakes accept() on POSIX; the socket is closed in start().
    socket_t listenSocket = listenSocket_.load();

    if (listenSocket != kInvalidSocket) {
        ::shutdown(listenSocket, kShutdownBoth);
    }
#endif
}

// ============================================================
// AOF recovery
// ============================================================

void TcpServer::recoverFromAof() {
    std::string persistedCommands;

    if (!aof_.load(persistedCommands)) {
        std::cerr << "Failed to load AOF file." << std::endl;
        return;
    }

    if (persistedCommands.empty()) {
        return;
    }

    RespParser recoveryParser;

    recoveryParser.append(
        persistedCommands.data(),
        persistedCommands.size()
    );

    // No AOF handler here, so replayed commands are not logged again.
    CommandHandler recoveryHandler(store_, nullptr);

    std::size_t replayed = 0;

    while (true) {
        RespValue request;

        ParseResult parseResult =
            recoveryParser.parse(request);

        if (parseResult == ParseResult::Incomplete) {
            break;
        }

        if (parseResult == ParseResult::Error) {
            std::cerr
                << "AOF recovery stopped: invalid RESP data."
                << std::endl;
            break;
        }

        if (recoveryHandler.execute(request).type() == RespType::Error) {
            std::cerr << "AOF recovery command failed." << std::endl;
        }

        ++replayed;
    }

    std::cout
        << "AOF recovery completed ("
        << replayed
        << " commands)."
        << std::endl;
}

// ============================================================
// Worker event loop
// ============================================================

void TcpServer::workerLoop(Worker& worker) {
    std::vector<std::unique_ptr<ClientSession>> sessions;
    std::vector<pollfd_t> pollFds;

    while (running_.load()) {
        // Pick up newly accepted clients. Sleep here while idle.
        {
            std::unique_lock<std::mutex> lock(worker.pendingMutex);

            if (sessions.empty()) {
                worker.pendingReady.wait_for(
                    lock,
                    std::chrono::milliseconds(100),
                    [&] {
                        return !worker.pending.empty() ||
                            !running_.load();
                    }
                );
            }

            for (socket_t clientSocket : worker.pending) {
                sessions.push_back(
                    std::make_unique<ClientSession>(
                        clientSocket,
                        store_,
                        aof_
                    )
                );
            }

            worker.pending.clear();
        }

        if (!running_.load() || sessions.empty()) {
            continue;
        }

        pollFds.resize(sessions.size());

        for (std::size_t i = 0; i < sessions.size(); ++i) {
            pollFds[i].fd = sessions[i]->socket();
            pollFds[i].events = POLLIN;
            pollFds[i].revents = 0;
        }

        int ready = pollSockets(
            pollFds.data(),
            pollFds.size(),
            kPollTimeoutMs
        );

        if (ready <= 0) {
            continue;
        }

        // Walk backwards so closed sessions can be removed in place.
        for (std::size_t i = sessions.size(); i-- > 0;) {
            short events = pollFds[i].revents;

            if (events == 0) {
                continue;
            }

            bool keepOpen = false;

            if (events & POLLIN) {
                keepOpen = sessions[i]->onReadable();
            }

            if (!keepOpen) {
                closeSocket(sessions[i]->socket());

                sessions[i] = std::move(sessions.back());
                sessions.pop_back();
            }
        }
    }

    // Shutdown: close every client this worker still owns.
    for (auto& session : sessions) {
        closeSocket(session->socket());
    }

    std::lock_guard<std::mutex> lock(worker.pendingMutex);

    for (socket_t clientSocket : worker.pending) {
        closeSocket(clientSocket);
    }

    worker.pending.clear();
}

// ============================================================
// Active expiration
// ============================================================

void TcpServer::sweeperLoop() {
    while (true) {
        std::unique_lock<std::mutex> lock(sweeperMutex_);

        sweeperWake_.wait_for(
            lock,
            kSweepInterval,
            [this] {
                return !running_.load();
            }
        );

        if (!running_.load()) {
            return;
        }

        lock.unlock();

        store_.removeExpired();
    }
}

// ============================================================
// Start
// ============================================================

bool TcpServer::start() {
    if (!initSockets()) {
        std::cerr << "Socket library initialisation failed." << std::endl;
        return false;
    }

    socket_t listenSocket = createListeningSocket(port_);

    if (listenSocket == kInvalidSocket) {
        cleanupSockets();
        return false;
    }

    recoverFromAof();

    running_.store(true);
    listenSocket_.store(listenSocket);

    TcpServer* expected = nullptr;
    bool ownsShutdownHandler =
        activeServer.compare_exchange_strong(expected, this);

    if (ownsShutdownHandler) {
        installShutdownHandler();
    }

    for (std::size_t i = 0; i < workerCount_; ++i) {
        workers_.push_back(std::make_unique<Worker>());

        Worker& worker = *workers_.back();

        worker.thread = std::thread(
            [this, &worker] {
                workerLoop(worker);
            }
        );
    }

    sweeper_ = std::thread([this] {
        sweeperLoop();
    });

    std::cout
        << "MiniRedis listening on port "
        << port_
        << " with "
        << workerCount_
        << " worker threads."
        << std::endl;

    ready_.store(true);

    // ---------------------------------------------------------
    // Accept loop: hand each client to a worker (round robin).
    // ---------------------------------------------------------

    std::size_t nextWorker = 0;

    while (running_.load()) {
        sockaddr_in clientAddress{};

#ifdef _WIN32
        int addressLength = sizeof(clientAddress);
#else
        socklen_t addressLength = sizeof(clientAddress);
#endif

        socket_t clientSocket = ::accept(
            listenSocket,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &addressLength
        );

        if (clientSocket == kInvalidSocket) {
            if (!running_.load()) {
                break;
            }

            continue;
        }

        if (!running_.load()) {
            closeSocket(clientSocket);
            break;
        }

        setNoDelay(clientSocket);

        Worker& worker = *workers_[nextWorker];

        nextWorker = (nextWorker + 1) % workers_.size();

        {
            std::lock_guard<std::mutex> lock(worker.pendingMutex);
            worker.pending.push_back(clientSocket);
        }

        worker.pendingReady.notify_one();
    }

    // ---------------------------------------------------------
    // Shutdown
    // ---------------------------------------------------------

    std::cout << "Stopping server..." << std::endl;

    ready_.store(false);
    running_.store(false);

    {
        std::lock_guard<std::mutex> lock(sweeperMutex_);
    }
    sweeperWake_.notify_all();

    for (auto& worker : workers_) {
        {
            std::lock_guard<std::mutex> lock(worker->pendingMutex);
        }
        worker->pendingReady.notify_all();
    }

    for (auto& worker : workers_) {
        if (worker->thread.joinable()) {
            worker->thread.join();
        }
    }

    workers_.clear();

    if (sweeper_.joinable()) {
        sweeper_.join();
    }

    socket_t remaining = listenSocket_.exchange(kInvalidSocket);

    if (remaining != kInvalidSocket) {
        closeSocket(remaining);
    }

    if (ownsShutdownHandler) {
        removeShutdownHandler();
        activeServer.store(nullptr);
    }

    cleanupSockets();

    std::cout << "MiniRedis server shutdown complete." << std::endl;

    return true;
}
