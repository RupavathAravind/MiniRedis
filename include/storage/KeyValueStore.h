#pragma once

#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Thread-safe in-memory store.
//
// Locking: read-only operations take a shared lock, so many clients can
// read at the same time; writes take an exclusive lock (writer-fair, so
// heavy read traffic cannot starve writes). Read operations
// never modify the maps: an expired key is simply reported as missing and
// is removed later by a write to that key or by removeExpired(), which the
// server calls periodically (active expiration).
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

    bool expire(
        const std::string& key,
        long long seconds
    );

    long long ttl(
        const std::string& key
    ) const;

    // Removes every expired key and returns how many were removed.
    std::size_t removeExpired();

    // ========================================================
    // Hash operations
    // ========================================================

    bool hashSet(
        const std::string& key,
        const std::string& field,
        const std::string& value
    );

    bool hashGet(
        const std::string& key,
        const std::string& field,
        std::string& value
    ) const;

    bool hashDelete(
        const std::string& key,
        const std::string& field
    );

    bool hashExists(
        const std::string& key,
        const std::string& field
    ) const;

    std::vector<std::string> hashGetAll(
        const std::string& key
    ) const;

    std::size_t hashSize(
        const std::string& key
    ) const;

    // ========================================================
    // List operations
    // ========================================================

    bool listPushFront(
        const std::string& key,
        const std::string& value
    );

    bool listPushBack(
        const std::string& key,
        const std::string& value
    );

    bool listPopFront(
        const std::string& key,
        std::string& value
    );

    bool listPopBack(
        const std::string& key,
        std::string& value
    );

    std::size_t listSize(
        const std::string& key
    ) const;

    std::vector<std::string> listRange(
        const std::string& key,
        long long start,
        long long stop
    ) const;

    // ========================================================
    // Set operations
    // ========================================================

    std::size_t setAdd(
        const std::string& key,
        const std::string& member
    );

    std::size_t setRemove(
        const std::string& key,
        const std::string& member
    );

    bool setIsMember(
        const std::string& key,
        const std::string& member
    ) const;

    std::vector<std::string> setMembers(
        const std::string& key
    ) const;

    std::size_t setSize(
        const std::string& key
    ) const;

private:
    using Clock =
        std::chrono::steady_clock;

    struct Entry {
        std::string value;

        std::optional<
            Clock::time_point
        > expiresAt;
    };

    struct HashEntry {
        std::unordered_map<
            std::string,
            std::string
        > fields;

        std::optional<
            Clock::time_point
        > expiresAt;
    };

    struct ListEntry {
        std::vector<std::string> values;

        std::optional<
            Clock::time_point
        > expiresAt;
    };

    struct SetEntry {
        std::unordered_set<
            std::string
        > members;

        std::optional<
            Clock::time_point
        > expiresAt;
    };

    bool isExpired(
        const Entry& entry
    ) const;

    bool isHashExpired(
        const HashEntry& entry
    ) const;

    bool isListExpired(
        const ListEntry& entry
    ) const;

    bool isSetExpired(
        const SetEntry& entry
    ) const;

    // See ReadLock/WriteLock in KeyValueStore.cpp.
    mutable std::mutex gate_;
    mutable std::shared_mutex mutex_;

    std::unordered_map<
        std::string,
        Entry
    > data_;

    std::unordered_map<
        std::string,
        HashEntry
    > hashes_;

    std::unordered_map<
        std::string,
        ListEntry
    > lists_;

    std::unordered_map<
        std::string,
        SetEntry
    > sets_;
};
