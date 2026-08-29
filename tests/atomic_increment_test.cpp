#include "storage/KeyValueStore.h"

#include <cassert>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    KeyValueStore store;

    constexpr int clientCount = 20;
    constexpr int operationsPerClient = 1000;

    std::vector<std::thread> threads;

    for (int client = 0; client < clientCount; ++client) {
        threads.emplace_back(
            [&store]() {
                for (int i = 0;
                     i < operationsPerClient;
                     ++i) {

                    long long result = 0;

                    bool success =
                        store.increment(
                            "counter",
                            result
                        );

                    assert(success);
                }
            }
        );
    }

    for (auto& thread : threads) {
        thread.join();
    }

    std::string finalValue;

    bool found =
        store.get(
            "counter",
            finalValue
        );

    assert(found);

    long long expected =
        static_cast<long long>(
            clientCount
        ) * operationsPerClient;

    long long actual =
        std::stoll(finalValue);

    std::cout
        << "Expected counter: "
        << expected
        << std::endl;

    std::cout
        << "Actual counter: "
        << actual
        << std::endl;

    assert(actual == expected);

    std::cout
        << "Atomic increment test passed."
        << std::endl;

    return 0;
}