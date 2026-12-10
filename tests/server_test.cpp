// End-to-end test: starts the server on a test port, connects many
// clients at once (more clients than worker threads), and checks SET/GET,
// pipelining, TTL and clean shutdown.

#include "network/TcpServer.h"
#include "RespClient.h"

#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr int kPort = 16391;
const char* kAofFile = "server_test.aof";

void waitUntilReady(const TcpServer& server) {
    for (int i = 0; i < 3000 && !server.isReady(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    assert(server.isReady());
}

} // namespace

int main() {
    std::remove(kAofFile);

    assert(initSockets());

    // 2 workers and 64 clients: clients beyond the worker count must still
    // be served (no client may be starved by a busy worker).
    auto server = std::make_unique<TcpServer>(kPort, 2, kAofFile);

    std::thread serverThread([&server] {
        bool started = server->start();
        assert(started);
        (void)started;
    });

    waitUntilReady(*server);

    // --- Basic commands ---------------------------------------------------
    {
        RespClient client;
        assert(client.connect("127.0.0.1", kPort));

        std::string reply;
        assert(client.call({"PING"}, reply) && reply == "+PONG\r\n");
        assert(client.call({"SET", "name", "miniredis"}, reply) && reply == "+OK\r\n");
        assert(client.call({"GET", "name"}, reply) && reply == "$9\r\nminiredis\r\n");
        assert(client.call({"GET", "missing"}, reply) && reply == "$-1\r\n");
        assert(client.call({"EXPIRE", "name", "100"}, reply) && reply == ":1\r\n");
        assert(client.call({"SADD", "s", "a", "b"}, reply) && reply == ":2\r\n");
        assert(client.call({"SCARD", "s"}, reply) && reply == ":2\r\n");

        // Pipelining: three commands in one write, three replies back.
        assert(client.sendRaw(
            RespClient::encode({"INCR", "n"}) +
            RespClient::encode({"INCR", "n"}) +
            RespClient::encode({"GET", "n"})));

        assert(client.readReply(reply) && reply == ":1\r\n");
        assert(client.readReply(reply) && reply == ":2\r\n");
        assert(client.readReply(reply) && reply == "$1\r\n2\r\n");
    }

    // --- Many concurrent clients ------------------------------------------
    constexpr int kClients = 64;
    constexpr int kRequests = 200;

    std::atomic<int> failures{0};
    std::vector<std::thread> clients;

    for (int c = 0; c < kClients; ++c) {
        clients.emplace_back([c, &failures] {
            RespClient client;

            if (!client.connect("127.0.0.1", kPort)) {
                ++failures;
                return;
            }

            std::string reply;

            for (int i = 0; i < kRequests; ++i) {
                std::string key = "client:" + std::to_string(c) + ":" + std::to_string(i);
                std::string value = "v" + std::to_string(i);

                if (!client.call({"SET", key, value}, reply) || reply != "+OK\r\n") {
                    ++failures;
                    return;
                }

                std::string expected =
                    "$" + std::to_string(value.size()) + "\r\n" + value + "\r\n";

                if (!client.call({"GET", key}, reply) || reply != expected) {
                    ++failures;
                    return;
                }

                if (!client.call({"INCR", "shared"}, reply) || reply[0] != ':') {
                    ++failures;
                    return;
                }
            }
        });
    }

    for (auto& thread : clients) {
        thread.join();
    }

    assert(failures.load() == 0);

    {
        RespClient client;
        assert(client.connect("127.0.0.1", kPort));

        std::string reply;
        assert(client.call({"GET", "shared"}, reply));
        assert(reply == "$5\r\n" + std::to_string(kClients * kRequests) + "\r\n");
    }

    // --- Shutdown -----------------------------------------------------------
    server->stop();
    serverThread.join();
    server.reset();

    // --- AOF replay on restart ----------------------------------------------
    {
        auto restarted = std::make_unique<TcpServer>(kPort, 2, kAofFile);

        std::thread restartThread([&restarted] {
            restarted->start();
        });

        waitUntilReady(*restarted);

        RespClient client;
        assert(client.connect("127.0.0.1", kPort));

        std::string reply;
        assert(client.call({"GET", "shared"}, reply));
        assert(reply == "$5\r\n" + std::to_string(kClients * kRequests) + "\r\n");
        assert(client.call({"GET", "client:3:7"}, reply) && reply == "$2\r\nv7\r\n");

        client.close();
        restarted->stop();
        restartThread.join();
    }

    std::remove(kAofFile);
    cleanupSockets();

    std::cout << "All server integration tests passed." << std::endl;

    return 0;
}
