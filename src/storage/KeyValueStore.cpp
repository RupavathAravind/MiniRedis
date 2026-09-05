
#include "storage/KeyValueStore.h"

#include <charconv>
#include <chrono>

// ============================================================
// EXPIRATION HELPER
// ============================================================

bool KeyValueStore::isExpired(
    const Entry& entry
) const {
    if (!entry.expiresAt.has_value()) {
        return false;
    }

    return Clock::now() >=
           entry.expiresAt.value();
}

// ============================================================
// SET
// ============================================================

bool KeyValueStore::set(
    const std::string& key,
    const std::string& value
) {
    std::lock_guard<std::mutex> lock(mutex_);

    data_[key] = Entry{
        value,
        std::nullopt
    };

    // A normal string key replaces a hash
    // with the same key.
    hashes_.erase(key);

    return true;
}

// ============================================================
// GET
// ============================================================

bool KeyValueStore::get(
    const std::string& key,
    std::string& value
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator == data_.end()) {
        return false;
    }

    if (isExpired(iterator->second)) {
        return false;
    }

    value = iterator->second.value;

    return true;
}

// ============================================================
// DEL
// ============================================================

bool KeyValueStore::del(
    const std::string& key
) {
    std::lock_guard<std::mutex> lock(mutex_);

    bool deleted = false;

    auto stringIterator = data_.find(key);

    if (stringIterator != data_.end()) {
        data_.erase(stringIterator);
        deleted = true;
    }

    auto hashIterator = hashes_.find(key);

    if (hashIterator != hashes_.end()) {
        hashes_.erase(hashIterator);
        deleted = true;
    }

    return deleted;
}

// ============================================================
// EXISTS
// ============================================================

bool KeyValueStore::exists(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto stringIterator = data_.find(key);

    if (stringIterator != data_.end()) {
        if (!isExpired(stringIterator->second)) {
            return true;
        }

        return false;
    }

    auto hashIterator = hashes_.find(key);

    if (hashIterator == hashes_.end()) {
        return false;
    }

    if (isHashExpired(hashIterator->second)) {
        return false;
    }

    return true;
}

// ============================================================
// KEYS
// ============================================================

std::vector<std::string>
KeyValueStore::keys() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::string> result;

    for (const auto& entry : data_) {
        if (!isExpired(entry.second)) {
            result.push_back(entry.first);
        }
    }

    for (const auto& entry : hashes_) {
        if (!isHashExpired(entry.second)) {
            result.push_back(entry.first);
        }
    }

    return result;
}

// ============================================================
// SIZE
// ============================================================

std::size_t
KeyValueStore::size() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::size_t count = 0;

    for (const auto& entry : data_) {
        if (!isExpired(entry.second)) {
            ++count;
        }
    }

    for (const auto& entry : hashes_) {
        if (!isHashExpired(entry.second)) {
            ++count;
        }
    }

    return count;
}

// ============================================================
// INCR
// ============================================================

bool KeyValueStore::increment(
    const std::string& key,
    long long& result
) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator != data_.end() &&
        isExpired(iterator->second)) {

        data_.erase(iterator);
        iterator = data_.end();
    }

    if (iterator == data_.end()) {
        iterator = data_.emplace(
            key,
            Entry{
                "0",
                std::nullopt
            }
        ).first;
    }

    long long value = 0;

    const std::string& storedValue =
        iterator->second.value;

    const char* begin =
        storedValue.data();

    const char* end =
        begin + storedValue.size();

    auto parseResult =
        std::from_chars(
            begin,
            end,
            value
        );

    if (parseResult.ec != std::errc() ||
        parseResult.ptr != end) {
        return false;
    }

    ++value;

    iterator->second.value =
        std::to_string(value);

    // Redis-style increment removes the
    // existing expiration.
    iterator->second.expiresAt =
        std::nullopt;

    result = value;

    return true;
}

// ============================================================
// DECR
// ============================================================

bool KeyValueStore::decrement(
    const std::string& key,
    long long& result
) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator != data_.end() &&
        isExpired(iterator->second)) {

        data_.erase(iterator);
        iterator = data_.end();
    }

    if (iterator == data_.end()) {
        iterator = data_.emplace(
            key,
            Entry{
                "0",
                std::nullopt
            }
        ).first;
    }

    long long value = 0;

    const std::string& storedValue =
        iterator->second.value;

    const char* begin =
        storedValue.data();

    const char* end =
        begin + storedValue.size();

    auto parseResult =
        std::from_chars(
            begin,
            end,
            value
        );

    if (parseResult.ec != std::errc() ||
        parseResult.ptr != end) {
        return false;
    }

    --value;

    iterator->second.value =
        std::to_string(value);

    // Redis-style decrement removes the
    // existing expiration.
    iterator->second.expiresAt =
        std::nullopt;

    result = value;

    return true;
}

// ============================================================
// EXPIRE
// ============================================================

bool KeyValueStore::expire(
    const std::string& key,
    long long seconds
) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator != data_.end()) {
        if (isExpired(iterator->second)) {
            data_.erase(iterator);
            return false;
        }

        if (seconds <= 0) {
            data_.erase(iterator);
            return true;
        }

        iterator->second.expiresAt =
            Clock::now() +
            std::chrono::seconds(seconds);

        return true;
    }

    auto hashIterator = hashes_.find(key);

    if (hashIterator != hashes_.end()) {
        if (isHashExpired(hashIterator->second)) {
            hashes_.erase(hashIterator);
            return false;
        }

        if (seconds <= 0) {
            hashes_.erase(hashIterator);
            return true;
        }

        hashIterator->second.expiresAt =
            Clock::now() +
            std::chrono::seconds(seconds);

        return true;
    }

    return false;
}

// ============================================================
// TTL
// ============================================================

long long KeyValueStore::ttl(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator != data_.end()) {
        if (isExpired(iterator->second)) {
            return -2;
        }

        if (!iterator->second.expiresAt.has_value()) {
            return -1;
        }

        auto remaining =
            std::chrono::duration_cast<
                std::chrono::seconds
            >(
                iterator->second.expiresAt.value() -
                Clock::now()
            ).count();

        if (remaining < 0) {
            return -2;
        }

        return remaining;
    }

    auto hashIterator = hashes_.find(key);

    if (hashIterator != hashes_.end()) {
        if (isHashExpired(hashIterator->second)) {
            return -2;
        }

        if (!hashIterator->second.expiresAt.has_value()) {
            return -1;
        }

        auto remaining =
            std::chrono::duration_cast<
                std::chrono::seconds
            >(
                hashIterator->second.expiresAt.value() -
                Clock::now()
            ).count();

        if (remaining < 0) {
            return -2;
        }

        return remaining;
    }

    return -2;
}

// ============================================================
// HASH EXPIRATION HELPER
// ============================================================

bool KeyValueStore::isHashExpired(
    const HashEntry& entry
) const {
    if (!entry.expiresAt.has_value()) {
        return false;
    }

    return Clock::now() >=
           entry.expiresAt.value();
}

// ============================================================
// HSET
// ============================================================

bool KeyValueStore::hashSet(
    const std::string& key,
    const std::string& field,
    const std::string& value
) {
    std::lock_guard<std::mutex> lock(mutex_);

    // A hash key cannot simultaneously be
    // a normal string key.
    auto stringIterator =
        data_.find(key);

    if (stringIterator != data_.end()) {
        if (isExpired(stringIterator->second)) {
            data_.erase(stringIterator);
        } else {
            return false;
        }
    }

    auto iterator =
        hashes_.find(key);

    if (iterator != hashes_.end() &&
        isHashExpired(iterator->second)) {

        hashes_.erase(iterator);
        iterator = hashes_.end();
    }

    if (iterator == hashes_.end()) {
        iterator =
            hashes_.emplace(
                key,
                HashEntry{
                    {},
                    std::nullopt
                }
            ).first;
    }

    bool isNew =
        iterator->second.fields.find(field)
        ==
        iterator->second.fields.end();

    iterator->second.fields[field] =
        value;

    return isNew;
}

// ============================================================
// HGET
// ============================================================

bool KeyValueStore::hashGet(
    const std::string& key,
    const std::string& field,
    std::string& value
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end()) {
        return false;
    }

    if (isHashExpired(iterator->second)) {
        return false;
    }

    auto fieldIterator =
        iterator->second.fields.find(field);

    if (fieldIterator ==
        iterator->second.fields.end()) {

        return false;
    }

    value =
        fieldIterator->second;

    return true;
}

// ============================================================
// HDEL
// ============================================================

bool KeyValueStore::hashDelete(
    const std::string& key,
    const std::string& field
) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end()) {
        return false;
    }

    if (isHashExpired(iterator->second)) {
        hashes_.erase(iterator);
        return false;
    }

    bool deleted =
        iterator->second.fields.erase(field) > 0;

    if (iterator->second.fields.empty()) {
        hashes_.erase(iterator);
    }

    return deleted;
}

// ============================================================
// HEXISTS
// ============================================================

bool KeyValueStore::hashExists(
    const std::string& key,
    const std::string& field
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end()) {
        return false;
    }

    if (isHashExpired(iterator->second)) {
        return false;
    }

    return iterator->second.fields.find(field)
        != iterator->second.fields.end();
}

// ============================================================
// HGETALL
// ============================================================

std::vector<std::string>
KeyValueStore::hashGetAll(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::string> result;

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end()) {
        return result;
    }

    if (isHashExpired(iterator->second)) {
        return result;
    }

    result.reserve(
        iterator->second.fields.size() * 2
    );

    for (const auto& entry :
         iterator->second.fields) {

        result.push_back(entry.first);
        result.push_back(entry.second);
    }

    return result;
}

// ============================================================
// HLEN
// ============================================================

std::size_t KeyValueStore::hashSize(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end()) {
        return 0;
    }

    if (isHashExpired(iterator->second)) {
        return 0;
    }

    return iterator->second.fields.size();
}

// ============================================================
// LIST EXPIRATION
// ============================================================

bool KeyValueStore::isListExpired(
    const ListEntry& entry
) const {
    if (!entry.expiresAt.has_value()) {
        return false;
    }

    return Clock::now() >=
           entry.expiresAt.value();
}


// ============================================================
// LPUSH
// ============================================================

bool KeyValueStore::listPushFront(
    const std::string& key,
    const std::string& value
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator =
        lists_.find(key);

    if (iterator != lists_.end() &&
        isListExpired(iterator->second)) {

        lists_.erase(iterator);
        iterator = lists_.end();
    }

    if (iterator == lists_.end()) {
        iterator =
            lists_.emplace(
                key,
                ListEntry{
                    {},
                    std::nullopt
                }
            ).first;
    }

    iterator->second.values.insert(
        iterator->second.values.begin(),
        value
    );

    return true;
}


// ============================================================
// RPUSH
// ============================================================

bool KeyValueStore::listPushBack(
    const std::string& key,
    const std::string& value
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator =
        lists_.find(key);

    if (iterator != lists_.end() &&
        isListExpired(iterator->second)) {

        lists_.erase(iterator);
        iterator = lists_.end();
    }

    if (iterator == lists_.end()) {
        iterator =
            lists_.emplace(
                key,
                ListEntry{
                    {},
                    std::nullopt
                }
            ).first;
    }

    iterator->second.values.push_back(
        value
    );

    return true;
}


// ============================================================
// LPOP
// ============================================================

bool KeyValueStore::listPopFront(
    const std::string& key,
    std::string& value
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator =
        lists_.find(key);

    if (iterator == lists_.end()) {
        return false;
    }

    if (isListExpired(iterator->second)) {
        lists_.erase(iterator);
        return false;
    }

    if (iterator->second.values.empty()) {
        return false;
    }

    value =
        iterator->second.values.front();

    iterator->second.values.erase(
        iterator->second.values.begin()
    );

    if (iterator->second.values.empty()) {
        lists_.erase(iterator);
    }

    return true;
}


// ============================================================
// RPOP
// ============================================================

bool KeyValueStore::listPopBack(
    const std::string& key,
    std::string& value
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator =
        lists_.find(key);

    if (iterator == lists_.end()) {
        return false;
    }

    if (isListExpired(iterator->second)) {
        lists_.erase(iterator);
        return false;
    }

    if (iterator->second.values.empty()) {
        return false;
    }

    value =
        iterator->second.values.back();

    iterator->second.values.pop_back();

    if (iterator->second.values.empty()) {
        lists_.erase(iterator);
    }

    return true;
}


// ============================================================
// LLEN
// ============================================================

std::size_t KeyValueStore::listSize(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator =
        lists_.find(key);

    if (iterator == lists_.end()) {
        return 0;
    }

    if (isListExpired(iterator->second)) {
        lists_.erase(iterator);
        return 0;
    }

    return iterator->second.values.size();
}


// ============================================================
// LRANGE
// ============================================================

std::vector<std::string>
KeyValueStore::listRange(
    const std::string& key,
    long long start,
    long long stop
) const {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator =
        lists_.find(key);

    if (iterator == lists_.end()) {
        return {};
    }

    if (isListExpired(iterator->second)) {
        lists_.erase(iterator);
        return {};
    }

    const auto& values =
        iterator->second.values;

    if (values.empty()) {
        return {};
    }

    long long size =
        static_cast<long long>(
            values.size()
        );

    // Redis-style negative indexes.
    if (start < 0) {
        start += size;
    }

    if (stop < 0) {
        stop += size;
    }

    // Clamp indexes.
    if (start < 0) {
        start = 0;
    }

    if (stop < 0 ||
        start >= size ||
        start > stop) {
        return {};
    }

    if (stop >= size) {
        stop = size - 1;
    }

    std::vector<std::string> result;

    for (long long index = start;
         index <= stop;
         ++index) {

        result.push_back(
            values[
                static_cast<std::size_t>(
                    index
                )
            ]
        );
    }

    return result;
}

// ============================================================
// Set operations
// ============================================================

std::size_t KeyValueStore::setAdd(
    const std::string& key,
    const std::string& member
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator = sets_.find(key);

    if (iterator != sets_.end() &&
        isSetExpired(iterator->second)) {

        sets_.erase(iterator);
        iterator = sets_.end();
    }

    if (iterator == sets_.end()) {

        SetEntry entry;

        entry.members.insert(member);

        sets_.emplace(
            key,
            std::move(entry)
        );

        return 1;
    }

    auto result =
        iterator->second.members.insert(
            member
        );

    return result.second ? 1 : 0;
}


std::size_t KeyValueStore::setRemove(
    const std::string& key,
    const std::string& member
) {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator = sets_.find(key);

    if (iterator == sets_.end()) {
        return 0;
    }

    if (isSetExpired(iterator->second)) {

        sets_.erase(iterator);

        return 0;
    }

    std::size_t removed =
        iterator->second.members.erase(
            member
        );

    if (iterator->second.members.empty()) {
        sets_.erase(iterator);
    }

    return removed;
}


bool KeyValueStore::setIsMember(
    const std::string& key,
    const std::string& member
) const {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator = sets_.find(key);

    if (iterator == sets_.end()) {
        return false;
    }

    if (isSetExpired(iterator->second)) {

        sets_.erase(iterator);

        return false;
    }

    return
        iterator->second.members.find(member)
        != iterator->second.members.end();
}


std::vector<std::string>
KeyValueStore::setMembers(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator = sets_.find(key);

    if (iterator == sets_.end()) {
        return {};
    }

    if (isSetExpired(iterator->second)) {

        sets_.erase(iterator);

        return {};
    }

    std::vector<std::string> members;

    members.reserve(
        iterator->second.members.size()
    );

    for (const auto& member :
         iterator->second.members) {

        members.push_back(member);
    }

    return members;
}


std::size_t KeyValueStore::setSize(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(
        mutex_
    );

    auto iterator = sets_.find(key);

    if (iterator == sets_.end()) {
        return 0;
    }

    if (isSetExpired(iterator->second)) {

        sets_.erase(iterator);

        return 0;
    }

    return iterator->second.members.size();
}


// ============================================================
// Set expiration helper
// ============================================================

bool KeyValueStore::isSetExpired(
    const SetEntry& entry
) const {
    if (!entry.expiresAt.has_value()) {
        return false;
    }

    return Clock::now() >=
           entry.expiresAt.value();
}