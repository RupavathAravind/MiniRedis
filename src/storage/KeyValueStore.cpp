#include "storage/KeyValueStore.h"
#include <charconv>

bool KeyValueStore::set(
    const std::string& key,
    const std::string& value
) {
    std::lock_guard<std::mutex> lock(mutex_);

    data_[key] = value;

    return true;
}

bool KeyValueStore::get(
    const std::string& key,
    std::string& value
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator == data_.end()) {
        return false;
    }

    value = iterator->second;

    return true;
}

bool KeyValueStore::del(
    const std::string& key
) {
    std::lock_guard<std::mutex> lock(mutex_);

    return data_.erase(key) > 0;
}

bool KeyValueStore::exists(
    const std::string& key
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    return data_.find(key) != data_.end();
}

std::vector<std::string>
KeyValueStore::keys() const {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::string> result;

    result.reserve(data_.size());

    for (const auto& entry : data_) {
        result.push_back(entry.first);
    }

    return result;
}

std::size_t KeyValueStore::size() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return data_.size();
}

bool KeyValueStore::increment(
    const std::string& key,
    long long& result
) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator == data_.end()) {
        iterator =
            data_.emplace(
                key,
                "0"
            ).first;
    }

    long long value = 0;

    const std::string& storedValue =
        iterator->second;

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

    iterator->second =
        std::to_string(value);

    result = value;

    return true;
}


bool KeyValueStore::decrement(
    const std::string& key,
    long long& result
) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto iterator = data_.find(key);

    if (iterator == data_.end()) {
        iterator =
            data_.emplace(
                key,
                "0"
            ).first;
    }

    long long value = 0;

    const std::string& storedValue =
        iterator->second;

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

    iterator->second =
        std::to_string(value);

    result = value;

    return true;
}