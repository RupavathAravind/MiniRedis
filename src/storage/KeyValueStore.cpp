#include "storage/KeyValueStore.h"

#include <charconv>
#include <chrono>
#include <mutex>

namespace {

// Readers share the lock; writers get it exclusively.
//
// std::shared_mutex may prefer readers (it does on Linux/glibc), so a
// steady stream of reads could starve writes. To prevent that, every lock
// first passes a "gate" mutex: a writer holds the gate while it waits and
// writes, so new readers queue behind it, while readers release the gate
// immediately and still run in parallel with each other.
class ReadLock {
public:
    ReadLock(std::mutex& gate, std::shared_mutex& mutex)
        : mutex_(mutex) {
        {
            std::lock_guard<std::mutex> passGate(gate);
        }
        mutex_.lock_shared();
    }

    ~ReadLock() {
        mutex_.unlock_shared();
    }

    ReadLock(const ReadLock&) = delete;
    ReadLock& operator=(const ReadLock&) = delete;

private:
    std::shared_mutex& mutex_;
};

class WriteLock {
public:
    WriteLock(std::mutex& gate, std::shared_mutex& mutex)
        : gate_(gate),
          mutex_(mutex) {
        gate_.lock();
        mutex_.lock();
    }

    ~WriteLock() {
        mutex_.unlock();
        gate_.unlock();
    }

    WriteLock(const WriteLock&) = delete;
    WriteLock& operator=(const WriteLock&) = delete;

private:
    std::mutex& gate_;
    std::shared_mutex& mutex_;
};

// Shared INCR/DECR logic. Must be called with the write lock held.
template <typename Map, typename IsExpired>
bool addToInteger(
    Map& data,
    const std::string& key,
    long long delta,
    long long& result,
    IsExpired isExpired
) {
    auto iterator = data.find(key);

    if (iterator != data.end() &&
        isExpired(iterator->second)) {

        data.erase(iterator);
        iterator = data.end();
    }

    if (iterator == data.end()) {
        iterator = data.emplace(
            key,
            typename Map::mapped_type{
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

    value += delta;

    iterator->second.value =
        std::to_string(value);

    // Redis-style INCR/DECR removes the existing expiration.
    iterator->second.expiresAt =
        std::nullopt;

    result = value;

    return true;
}

} // namespace

// ============================================================
// EXPIRATION HELPERS
// ============================================================

bool KeyValueStore::isExpired(
    const Entry& entry
) const {
    return entry.expiresAt.has_value() &&
        Clock::now() >= entry.expiresAt.value();
}

bool KeyValueStore::isHashExpired(
    const HashEntry& entry
) const {
    return entry.expiresAt.has_value() &&
        Clock::now() >= entry.expiresAt.value();
}

bool KeyValueStore::isListExpired(
    const ListEntry& entry
) const {
    return entry.expiresAt.has_value() &&
        Clock::now() >= entry.expiresAt.value();
}

bool KeyValueStore::isSetExpired(
    const SetEntry& entry
) const {
    return entry.expiresAt.has_value() &&
        Clock::now() >= entry.expiresAt.value();
}

// ============================================================
// ACTIVE EXPIRATION
// ============================================================

std::size_t KeyValueStore::removeExpired() {
    WriteLock lock(gate_, mutex_);

    std::size_t removed = 0;

    for (auto it = data_.begin(); it != data_.end();) {
        if (isExpired(it->second)) {
            it = data_.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }

    for (auto it = hashes_.begin(); it != hashes_.end();) {
        if (isHashExpired(it->second)) {
            it = hashes_.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }

    for (auto it = lists_.begin(); it != lists_.end();) {
        if (isListExpired(it->second)) {
            it = lists_.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }

    for (auto it = sets_.begin(); it != sets_.end();) {
        if (isSetExpired(it->second)) {
            it = sets_.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }

    return removed;
}

// ============================================================
// SET
// ============================================================

bool KeyValueStore::set(
    const std::string& key,
    const std::string& value
) {
    WriteLock lock(gate_, mutex_);

    data_[key] = Entry{
        value,
        std::nullopt
    };

    // SET replaces a key of any other type.
    hashes_.erase(key);
    lists_.erase(key);
    sets_.erase(key);

    return true;
}

// ============================================================
// GET
// ============================================================

bool KeyValueStore::get(
    const std::string& key,
    std::string& value
) const {
    ReadLock lock(gate_, mutex_);

    auto iterator = data_.find(key);

    if (iterator == data_.end() ||
        isExpired(iterator->second)) {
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
    WriteLock lock(gate_, mutex_);

    bool deleted = false;

    auto stringIterator = data_.find(key);

    if (stringIterator != data_.end()) {
        deleted = !isExpired(stringIterator->second);
        data_.erase(stringIterator);
    }

    auto hashIterator = hashes_.find(key);

    if (hashIterator != hashes_.end()) {
        deleted = deleted || !isHashExpired(hashIterator->second);
        hashes_.erase(hashIterator);
    }

    auto listIterator = lists_.find(key);

    if (listIterator != lists_.end()) {
        deleted = deleted || !isListExpired(listIterator->second);
        lists_.erase(listIterator);
    }

    auto setIterator = sets_.find(key);

    if (setIterator != sets_.end()) {
        deleted = deleted || !isSetExpired(setIterator->second);
        sets_.erase(setIterator);
    }

    return deleted;
}

// ============================================================
// EXISTS
// ============================================================

bool KeyValueStore::exists(
    const std::string& key
) const {
    ReadLock lock(gate_, mutex_);

    auto stringIterator = data_.find(key);

    if (stringIterator != data_.end() &&
        !isExpired(stringIterator->second)) {
        return true;
    }

    auto hashIterator = hashes_.find(key);

    if (hashIterator != hashes_.end() &&
        !isHashExpired(hashIterator->second)) {
        return true;
    }

    auto listIterator = lists_.find(key);

    if (listIterator != lists_.end() &&
        !isListExpired(listIterator->second)) {
        return true;
    }

    auto setIterator = sets_.find(key);

    return setIterator != sets_.end() &&
        !isSetExpired(setIterator->second);
}

// ============================================================
// KEYS
// ============================================================

std::vector<std::string>
KeyValueStore::keys() const {
    ReadLock lock(gate_, mutex_);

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

    for (const auto& entry : lists_) {
        if (!isListExpired(entry.second)) {
            result.push_back(entry.first);
        }
    }

    for (const auto& entry : sets_) {
        if (!isSetExpired(entry.second)) {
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
    ReadLock lock(gate_, mutex_);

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

    for (const auto& entry : lists_) {
        if (!isListExpired(entry.second)) {
            ++count;
        }
    }

    for (const auto& entry : sets_) {
        if (!isSetExpired(entry.second)) {
            ++count;
        }
    }

    return count;
}

// ============================================================
// INCR / DECR
// ============================================================

bool KeyValueStore::increment(
    const std::string& key,
    long long& result
) {
    WriteLock lock(gate_, mutex_);

    return addToInteger(
        data_,
        key,
        1,
        result,
        [this](const Entry& entry) {
            return isExpired(entry);
        }
    );
}

bool KeyValueStore::decrement(
    const std::string& key,
    long long& result
) {
    WriteLock lock(gate_, mutex_);

    return addToInteger(
        data_,
        key,
        -1,
        result,
        [this](const Entry& entry) {
            return isExpired(entry);
        }
    );
}

// ============================================================
// EXPIRE
// ============================================================

bool KeyValueStore::expire(
    const std::string& key,
    long long seconds
) {
    WriteLock lock(gate_, mutex_);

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
    ReadLock lock(gate_, mutex_);

    std::optional<Clock::time_point> expiresAt;

    auto iterator = data_.find(key);

    if (iterator != data_.end()) {
        if (isExpired(iterator->second)) {
            return -2;
        }

        expiresAt = iterator->second.expiresAt;
    } else {
        auto hashIterator = hashes_.find(key);

        if (hashIterator == hashes_.end() ||
            isHashExpired(hashIterator->second)) {
            return -2;
        }

        expiresAt = hashIterator->second.expiresAt;
    }

    if (!expiresAt.has_value()) {
        return -1;
    }

    auto remaining =
        std::chrono::duration_cast<
            std::chrono::seconds
        >(
            expiresAt.value() -
            Clock::now()
        ).count();

    return remaining < 0 ? -2 : remaining;
}

// ============================================================
// HSET
// ============================================================

bool KeyValueStore::hashSet(
    const std::string& key,
    const std::string& field,
    const std::string& value
) {
    WriteLock lock(gate_, mutex_);

    // A hash key cannot simultaneously be a normal string key.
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
        iterator->second.fields.find(field) ==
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
    ReadLock lock(gate_, mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end() ||
        isHashExpired(iterator->second)) {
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
    WriteLock lock(gate_, mutex_);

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
    ReadLock lock(gate_, mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end() ||
        isHashExpired(iterator->second)) {
        return false;
    }

    return iterator->second.fields.find(field) !=
        iterator->second.fields.end();
}

// ============================================================
// HGETALL
// ============================================================

std::vector<std::string>
KeyValueStore::hashGetAll(
    const std::string& key
) const {
    ReadLock lock(gate_, mutex_);

    std::vector<std::string> result;

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end() ||
        isHashExpired(iterator->second)) {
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
    ReadLock lock(gate_, mutex_);

    auto iterator =
        hashes_.find(key);

    if (iterator == hashes_.end() ||
        isHashExpired(iterator->second)) {
        return 0;
    }

    return iterator->second.fields.size();
}

// ============================================================
// LPUSH / RPUSH
// ============================================================

bool KeyValueStore::listPushFront(
    const std::string& key,
    const std::string& value
) {
    WriteLock lock(gate_, mutex_);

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

bool KeyValueStore::listPushBack(
    const std::string& key,
    const std::string& value
) {
    WriteLock lock(gate_, mutex_);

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
// LPOP / RPOP
// ============================================================

bool KeyValueStore::listPopFront(
    const std::string& key,
    std::string& value
) {
    WriteLock lock(gate_, mutex_);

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

bool KeyValueStore::listPopBack(
    const std::string& key,
    std::string& value
) {
    WriteLock lock(gate_, mutex_);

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
    ReadLock lock(gate_, mutex_);

    auto iterator =
        lists_.find(key);

    if (iterator == lists_.end() ||
        isListExpired(iterator->second)) {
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
    ReadLock lock(gate_, mutex_);

    auto iterator =
        lists_.find(key);

    if (iterator == lists_.end() ||
        isListExpired(iterator->second)) {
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
    WriteLock lock(gate_, mutex_);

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
    WriteLock lock(gate_, mutex_);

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
    ReadLock lock(gate_, mutex_);

    auto iterator = sets_.find(key);

    if (iterator == sets_.end() ||
        isSetExpired(iterator->second)) {
        return false;
    }

    return iterator->second.members.find(member) !=
        iterator->second.members.end();
}

std::vector<std::string>
KeyValueStore::setMembers(
    const std::string& key
) const {
    ReadLock lock(gate_, mutex_);

    auto iterator = sets_.find(key);

    if (iterator == sets_.end() ||
        isSetExpired(iterator->second)) {
        return {};
    }

    return std::vector<std::string>(
        iterator->second.members.begin(),
        iterator->second.members.end()
    );
}

std::size_t KeyValueStore::setSize(
    const std::string& key
) const {
    ReadLock lock(gate_, mutex_);

    auto iterator = sets_.find(key);

    if (iterator == sets_.end() ||
        isSetExpired(iterator->second)) {
        return 0;
    }

    return iterator->second.members.size();
}
