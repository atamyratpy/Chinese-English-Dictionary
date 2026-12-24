// LruCache.hpp
// A fixed-capacity Least-Recently-Used cache (hash map + intrusive list).
//
// Scenario solved:
//   Repeated lookups of a few hot words dominate real usage.  Recomputing
//   them (and copying the Entry out of the tree/hash table every time) is
//   wasted work, yet an unbounded cache would leak memory on large dictionaries.
//   LRU keeps memory bounded while preserving the hot set.
//
// Design:
//   std::list<Item> holds the recency order (front = most recent), and an
//   unordered_map<Key, list::iterator> gives O(1) access to the node.  On a hit
//   the node is spliced to the front, which does not invalidate iterators.
//   Every operation is O(1) average.
//
// Not thread-safe by design; DictionaryService documents the threading model.

#pragma once

#include <cstddef>
#include <list>
#include <optional>
#include <unordered_map>
#include <utility>

namespace dictionary {

struct CacheStats {
    std::size_t hits = 0;
    std::size_t misses = 0;

    std::size_t lookups() const noexcept { return hits + misses; }

    double hitRate() const noexcept {
        const std::size_t total = lookups();
        return total == 0 ? 0.0 : static_cast<double>(hits) / static_cast<double>(total);
    }
};

template <typename Key, typename Value>
class LruCache {
public:
    explicit LruCache(std::size_t capacity = 0) : capacity_(capacity) {}

    /// Returns the cached value and marks the entry as most recently used.
    std::optional<Value> get(const Key& key) {
        auto it = map_.find(key);
        if (it == map_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        ++stats_.hits;
        items_.splice(items_.begin(), items_, it->second);  // O(1) move to front
        return it->second->second;
    }

    /// Inserts or refreshes an entry, evicting the least recently used one when
    /// the cache is full.  A capacity of zero disables caching entirely.
    void put(const Key& key, const Value& value) {
        if (capacity_ == 0) {
            return;
        }
        auto it = map_.find(key);
        if (it != map_.end()) {
            it->second->second = value;
            items_.splice(items_.begin(), items_, it->second);
            return;
        }
        items_.emplace_front(key, value);
        map_.emplace(key, items_.begin());
        if (items_.size() > capacity_) {
            evictLeastRecent();
        }
    }

    /// Invalidates one key (called when the dictionary is edited).
    bool erase(const Key& key) {
        auto it = map_.find(key);
        if (it == map_.end()) {
            return false;
        }
        items_.erase(it->second);
        map_.erase(it);
        return true;
    }

    bool contains(const Key& key) const { return map_.find(key) != map_.end(); }

    void clear() {
        items_.clear();
        map_.clear();
        // Cumulative statistics are intentionally preserved across clear().
    }

    void resetStats() { stats_ = CacheStats{}; }

    std::size_t size() const noexcept { return items_.size(); }
    std::size_t capacity() const noexcept { return capacity_; }
    const CacheStats& stats() const noexcept { return stats_; }

private:
    using Item = std::pair<Key, Value>;

    void evictLeastRecent() {
        const Key victim = items_.back().first;
        map_.erase(victim);
        items_.pop_back();
    }

    std::list<Item> items_;
    std::unordered_map<Key, typename std::list<Item>::iterator> map_;
    std::size_t capacity_;
    CacheStats stats_;
};

}  // namespace dictionary
