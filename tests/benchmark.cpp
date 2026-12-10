// MiniRedis load generator.
//
// Opens N client connections, then runs a SET phase and a GET phase in
// which every client sends requests one at a time and waits for each reply
// (no pipelining). Reports throughput and latency percentiles per phase.
//
// Usage: benchmark [host] [port] [requests_per_client] [clients...]
// Example: benchmark 127.0.0.1 6379 2000 50 100 200

#include "RespClient.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

struct PhaseResult {
    double opsPerSecond = 0;
    double p50 = 0;
    double p95 = 0;
    double p99 = 0;
    long long errors = 0;
};

double percentile(std::vector<double>& sorted, double p) {
    if (sorted.empty()) {
        return 0;
    }

    std::size_t index = static_cast<std::size_t>(p * static_cast<double>(sorted.size() - 1));
    return sorted[index];
}

// Simple reusable start gate for the client threads.
class Gate {
public:
    void open(int phase) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            phase_ = phase;
        }
        cv_.notify_all();
    }

    void waitFor(int phase) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [&] { return phase_ >= phase; });
    }

private:
    std::mutex mutex_;
    std::condition_variable cv_;
    int phase_ = 0;
};

std::vector<PhaseResult> runBenchmark(
    const std::string& host,
    int port,
    int clients,
    int requests
) {
    const std::string value(16, 'x');
    const std::string expectedGet = "$16\r\n" + value + "\r\n";

    // latencies[phase][client] in microseconds
    std::vector<std::vector<std::vector<double>>> latencies(
        2, std::vector<std::vector<double>>(static_cast<std::size_t>(clients)));

    std::atomic<long long> errors[2] = {{0}, {0}};
    std::atomic<int> connected{0};
    std::atomic<int> finished{0};
    Gate gate;

    std::vector<std::thread> threads;

    for (int c = 0; c < clients; ++c) {
        threads.emplace_back([&, c] {
            RespClient client;
            bool ok = client.connect(host, port);
            ++connected;

            for (int phase = 0; phase < 2; ++phase) {
                gate.waitFor(phase + 1);

                auto& samples = latencies[static_cast<std::size_t>(phase)][static_cast<std::size_t>(c)];
                samples.reserve(static_cast<std::size_t>(requests));

                std::string reply;

                for (int i = 0; ok && i < requests; ++i) {
                    std::string key = "bench:" + std::to_string(c) + ":" + std::to_string(i);

                    std::string command = phase == 0
                        ? RespClient::encode({"SET", key, value})
                        : RespClient::encode({"GET", key});

                    auto start = Clock::now();

                    if (!client.sendRaw(command) || !client.readReply(reply)) {
                        ok = false;
                        break;
                    }

                    auto end = Clock::now();

                    if (reply != (phase == 0 ? "+OK\r\n" : expectedGet)) {
                        ++errors[phase];
                    }

                    samples.push_back(
                        std::chrono::duration<double, std::micro>(end - start).count());
                }

                if (!ok) {
                    ++errors[phase];
                }

                ++finished;
            }
        });
    }

    while (connected.load() < clients) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    std::vector<PhaseResult> results(2);

    for (int phase = 0; phase < 2; ++phase) {
        int target = clients * (phase + 1);

        auto start = Clock::now();
        gate.open(phase + 1);

        while (finished.load() < target) {
            std::this_thread::sleep_for(std::chrono::microseconds(200));
        }

        double seconds = std::chrono::duration<double>(Clock::now() - start).count();

        std::vector<double> all;

        for (auto& samples : latencies[static_cast<std::size_t>(phase)]) {
            all.insert(all.end(), samples.begin(), samples.end());
        }

        std::sort(all.begin(), all.end());

        PhaseResult& result = results[static_cast<std::size_t>(phase)];
        result.opsPerSecond = static_cast<double>(all.size()) / seconds;
        result.p50 = percentile(all, 0.50);
        result.p95 = percentile(all, 0.95);
        result.p99 = percentile(all, 0.99);
        result.errors = errors[phase].load();
    }

    for (auto& thread : threads) {
        thread.join();
    }

    return results;
}

} // namespace

int main(int argc, char* argv[]) {
    std::string host = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? std::atoi(argv[2]) : 6379;
    int requests = argc > 3 ? std::atoi(argv[3]) : 2000;

    std::vector<int> clientCounts;

    for (int i = 4; i < argc; ++i) {
        clientCounts.push_back(std::atoi(argv[i]));
    }

    if (clientCounts.empty()) {
        clientCounts = {50, 100, 200};
    }

    if (!initSockets()) {
        std::cerr << "Socket initialisation failed." << std::endl;
        return 1;
    }

    {
        RespClient probe;

        if (!probe.connect(host, port)) {
            std::cerr << "Cannot connect to " << host << ":" << port << std::endl;
            return 1;
        }
    }

    std::printf("MiniRedis benchmark: %d requests per client, 16-byte values, no pipelining\n\n", requests);
    std::printf("| Clients | Command | Ops/sec | p50 (ms) | p95 (ms) | p99 (ms) | Errors |\n");
    std::printf("|--------:|---------|--------:|---------:|---------:|---------:|-------:|\n");

    bool anyErrors = false;

    for (int clients : clientCounts) {
        std::vector<PhaseResult> results = runBenchmark(host, port, clients, requests);

        const char* names[2] = {"SET", "GET"};

        for (int phase = 0; phase < 2; ++phase) {
            const PhaseResult& r = results[static_cast<std::size_t>(phase)];

            std::printf("| %7d | %-7s | %7.0f | %8.3f | %8.3f | %8.3f | %6lld |\n",
                clients, names[phase], r.opsPerSecond,
                r.p50 / 1000.0, r.p95 / 1000.0, r.p99 / 1000.0, r.errors);

            anyErrors = anyErrors || r.errors > 0;
        }

        std::fflush(stdout);
    }

    cleanupSockets();

    return anyErrors ? 1 : 0;
}
