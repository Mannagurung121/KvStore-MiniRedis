#include "Kvstore.h"

void KVStore::set(const std::string& key, const std::string& value) {
    std::lock_guard<std::mutex> lock(mtx);
    store[key] = value;
}

std::optional<std::string> KVStore::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = store.find(key);
    if (it != store.end())
        return it->second;
    return std::nullopt;
}

bool KVStore::del(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx);
    return store.erase(key) > 0;
}

bool KVStore::exists(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx);
    return store.count(key) > 0;
}

void KVStore::clear() {
    std::lock_guard<std::mutex> lock(mtx);
    store.clear();
}