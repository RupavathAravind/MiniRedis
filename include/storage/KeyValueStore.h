#pragma once

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class KeyValueStore {
public:
    bool set(
        const std::string& key,
        const std::string& value
    );

    bool get(
        const std::string& key,
        std::string& value
    ) const;

    bool del(
        const std::string& key
    );

    bool exists(
        const std::string& key
    ) const;

    std::vector<std::string> keys() const;

    std::size_t size() const;

    bool increment(
        const std::string& key,
        long long& result
    );

    bool decrement(
        const std::string& key,
        long long& result
    );

private:
    mutable std::mutex mutex_;

    std::unordered_map<
        std::string,
        std::string
    > data_;
};