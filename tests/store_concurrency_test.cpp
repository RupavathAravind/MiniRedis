// Many reader and writer threads use the store at the same time while
// the expiry sweep runs. Checks the final counter values are exact.
// (Readers run a fixed number of reads and the sweeper pauses between
// sweeps, like the real server's once-per-second sweeper, so no thread
// spins on the lock forever.)

#include "storage/KeyValueStore.h"

#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

int main() {
    KeyValueStore store;

    constexpr int kWriters = 8;
    constexpr int kReaders = 8;
    constexpr int kIterations = 5000;
    constexpr int kReadsPerReader = 20000;

    std::atomic<bool> writersDone{false};
    std::vector<std::thread> threads;

    for (int w = 0; w < kWriters; ++w) {
        threads.emplace_back([&store, w] {
            for (int i = 0; i < kIterations; ++i) {
                long long result = 0;
                assert(store.increment("counter", result));

                std::string key = "key:" + std::to_string(w) + ":" + std::to_string(i);
                store.set(key, "value");

                if (i % 10 == 0) {
                    store.expire(key, 0);
                }
            }
        });
    }

    for (int r = 0; r < kReaders; ++r) {
        threads.emplace_back([&store] {
            std::string value;

            for (int i = 0; i < kReadsPerReader; ++i) {
                store.get("counter", value);
                store.exists("key:0:0");
                store.ttl("counter");

                if (i % 100 == 0) {
                    store.size();
                }
            }
        });
    }

    std::thread sweeper([&store, &writersDone] {
        while (!writersDone.load()) {
            store.removeExpired();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });

    for (int w = 0; w < kWriters; ++w) {
        threads[static_cast<std::size_t>(w)].join();
    }

    writersDone.store(true);

    for (std::size_t i = kWriters; i < threads.size(); ++i) {
        threads[i].join();
    }

    sweeper.join();

    std::string value;
    assert(store.get("counter", value));
    assert(value == std::to_string(kWriters * kIterations));

    // Every 10th key was deleted with EXPIRE 0.
    std::size_t expectedKeys =
        1 + static_cast<std::size_t>(kWriters) * (kIterations - kIterations / 10);
    assert(store.size() == expectedKeys);

    std::cout << "All store concurrency tests passed." << std::endl;

    return 0;
}
