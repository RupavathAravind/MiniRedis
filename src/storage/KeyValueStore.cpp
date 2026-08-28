#include "storage/KeyValueStore.h"

bool KeyValueStore::set(
    const std::string& key,
    const std::string& value
) {
    data_[key] = value;

    return true;
}

bool KeyValueStore::get(
    const std::string& key,
    std::string& value
) const {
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
    return data_.erase(key) > 0;
}

bool KeyValueStore::exists(
    const std::string& key
) const {
    return data_.find(key) != data_.end();
}

std::vector<std::string>
KeyValueStore::keys() const {
    std::vector<std::string> result;

    result.reserve(data_.size());

    for (const auto& entry : data_) {
        result.push_back(entry.first);
    }

    return result;
}

std::size_t KeyValueStore::size() const {
    return data_.size();
}