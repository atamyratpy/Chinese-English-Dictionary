// HashDictionary.hpp
// Storage strategy #1: hand-written hash table with separate chaining.
//
// Why write our own hash table instead of wrapping std::unordered_map?
//   The course asks us to demonstrate how a dictionary works under the hood.
//   This implementation manages its own prime-sized bucket array, computes
//   FNV-1a hashes, resolves collisions via std::list chains, and automatically
//   rehashes via zero-copy node splicing when the load factor exceeds 0.75.
//
// Expected complexity (n entries, k = key length):
//   insert / update / erase / find : O(k) average, O(n) worst case
//   prefix                         : O(n * k)  (no ordering information)
//   keys                           : O(n log n) (must sort before returning)
//
// This back end is the right choice for "look up one exact word as fast as
// possible".  It cannot answer ordered queries, which is exactly why the
// project also ships BstDictionary.

#pragma once

#include <cstddef>
#include <list>
#include <optional>
#include <string>
#include <vector>

#include "dictionary/IDictionary.hpp"

namespace dictionary {

class HashDictionary : public IDictionary {
public:
    static constexpr double kMaxLoadFactor = 0.75;
    static constexpr std::size_t kInitialBuckets = 17;

    HashDictionary();

    bool insert(const Entry& entry) override;
    bool update(const Entry& entry) override;
    bool erase(const std::string& headword) override;
    std::optional<Entry> find(const std::string& headword) const override;
    bool contains(const std::string& headword) const override;
    std::size_t size() const noexcept override;
    void clear() noexcept override;
    std::vector<std::string> keys() const override;
    std::vector<Entry> prefix(const std::string& prefix, std::size_t limit) const override;
    std::string backendName() const override { return "HashTable"; }

    /// Pre-sizes the bucket array; avoids repeated rehashing during bulk import.
    void reserve(std::size_t entryCount);

    /// Diagnostics exposed for unit tests and the design report.
    std::size_t bucketCount() const noexcept { return buckets_.size(); }
    double loadFactor() const noexcept;
    std::size_t maxBucketLength() const noexcept;

private:
    using Chain = std::list<Entry>;

    std::vector<Chain> buckets_;
    std::size_t size_ = 0;

    static std::size_t hashKey(const std::string& key) noexcept;
    std::size_t bucketIndex(const std::string& key) const noexcept;
    void rehash(std::size_t minBuckets);
};

}  // namespace dictionary
