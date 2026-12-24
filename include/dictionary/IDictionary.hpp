// IDictionary.hpp
// The abstract contract every storage strategy must satisfy.
//
// Why an interface first?
//   The assignment asks for "a dictionary based searching system".  The word
//   "dictionary" hides two different decisions:
//     1. What is stored (Entry, see Types.hpp).
//     2. How keys are indexed (hash table, binary search tree, trie, ...).
//   Separating them lets the same application code run on top of any index and
//   lets us *measure* the differences instead of guessing.  This is the
//   Strategy pattern: DictionaryService owns an IDictionary and can swap the
//   concrete implementation at run time.
//
// Contract (applies to every implementation):
//   * Keys are ASCII-lowercased and trimmed by the *caller* (DictionaryService).
//     Back ends therefore do byte-wise comparison and never call setlocale().
//   * insert()    : false if the key already exists, true if it was added.
//   * update()    : false if the key does not exist, true if it was replaced.
//   * erase()     : false if the key does not exist, true if it was removed.
//   * find()      : returns a *copy*; std::nullopt when absent.  Copies keep
//                   the API safe against iterator/pointer invalidation inside
//                   the back end; the service layer adds an LRU cache when the
//                   copying cost matters.
//   * prefix()    : returns at most `limit` entries whose key starts with the
//                   given prefix, in ascending key order.
//   * keys()      : ascending order is guaranteed where the data structure
//                   supports ordering cheaply; hash-based back ends sort before
//                   returning.
//   * All methods are noexcept-free and may throw std::bad_alloc only.

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "dictionary/Types.hpp"

namespace dictionary {

class IDictionary {
public:
    virtual ~IDictionary() = default;

    virtual bool insert(const Entry& entry) = 0;
    virtual bool update(const Entry& entry) = 0;
    virtual bool erase(const std::string& headword) = 0;
    virtual std::optional<Entry> find(const std::string& headword) const = 0;
    virtual bool contains(const std::string& headword) const = 0;
    virtual std::size_t size() const noexcept = 0;
    virtual void clear() noexcept = 0;
    virtual std::vector<std::string> keys() const = 0;
    virtual std::vector<Entry> prefix(const std::string& prefix, std::size_t limit) const = 0;

    /// Human-readable back-end name, used by the CLI and the benchmark report.
    virtual std::string backendName() const = 0;
};

}  // namespace dictionary
