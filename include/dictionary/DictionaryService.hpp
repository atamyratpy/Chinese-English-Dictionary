// DictionaryService.hpp
// Application-level facade: the only class the CLI (and tests) talk to.
//
// Responsibilities (and the open issues they solve):
//   1. Key normalisation          -> " Abandon " and "abandon" are one entry.
//   2. Back-end strategy          -> hash table or BST, switchable at run time.
//   3. Prefix / autocomplete      -> TrieIndex, O(prefix length + matches).
//   4. Chinese -> English lookup  -> a reverse index maintained incrementally.
//   5. Hot-word performance       -> bounded LRU cache with hit-rate stats.
//   6. Reversible edits           -> undo/redo through UndoManager.
//   7. Navigation                 -> SearchHistory (LIFO) for "previous word".
//   8. Metrics                    -> search frequency + top-N report.
//   9. Persistence                -> CsvStorage, atomic save, validated load.
//
// Error policy:
//   * Invalid input (empty headword, no senses, empty meaning) throws
//     ValidationError; the CLI catches it and prints a readable message.
//   * Normal "not found / duplicate / missing" outcomes return false or
//     std::nullopt, because they are expected control flow, not errors.
//
// Threading: not thread-safe.  A single UI thread is assumed; this is stated
// explicitly instead of hiding data races behind a mutex that would serialise
// every read.  (Future work: shared_mutex for readers, see docs/DESIGN.md.)

#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "dictionary/IDictionary.hpp"
#include "dictionary/LruCache.hpp"
#include "dictionary/SearchHistory.hpp"
#include "dictionary/TrieIndex.hpp"
#include "dictionary/Types.hpp"
#include "dictionary/UndoManager.hpp"

namespace dictionary {

class DictionaryService {
public:
    /// Takes ownership of a back end.  cacheCapacity == 0 disables the cache.
    explicit DictionaryService(std::unique_ptr<IDictionary> store,
                               std::size_t cacheCapacity = 128);

    DictionaryService(const DictionaryService&) = delete;
    DictionaryService& operator=(const DictionaryService&) = delete;

    // ---- Mutation -------------------------------------------------------
    /// Adds a new entry.  Returns false if the headword already exists.
    bool addEntry(const Entry& entry);

    /// Replaces the whole record of an existing headword.  False if absent.
    bool updateEntry(const Entry& entry);

    /// Deletes a headword.  False if absent.
    bool removeEntry(const std::string& headword);

    /// Removes every entry (indexes, cache, undo history and counters too).
    void clear();

    // ---- Retrieval ------------------------------------------------------
    /// English -> Chinese.  Normalises the key, updates cache/history/counters.
    std::optional<Entry> lookup(const std::string& headword);

    /// Read-only lookup used for UI display: no cache traffic, no history,
    /// no search counter.  Keeps internal screens from polluting user statistics.
    std::optional<Entry> peekEntry(const std::string& headword) const;

    bool contains(const std::string& headword) const;

    /// Chinese -> English.  Exact match first; if none, a substring scan of the
    /// reverse index is used and the result is flagged by being non-empty only.
    std::vector<std::string> reverseLookup(const std::string& chinese, std::size_t limit = 20) const;

    /// Autocomplete from the trie, lexicographic, at most `limit` words.
    std::vector<std::string> suggest(const std::string& prefix, std::size_t limit = 10) const;

    /// Prefix search executed by the *storage back end* (shows the difference
    /// in cost between hash and BST; used by the benchmark).
    std::vector<Entry> prefixEntries(const std::string& prefix, std::size_t limit = 10) const;

    /// Typo tolerance: Levenshtein distance <= maxDistance, best matches first.
    std::vector<std::string> fuzzySearch(const std::string& headword,
                                         std::size_t maxDistance = 2,
                                         std::size_t limit = 10) const;

    // ---- Editing history ------------------------------------------------
    bool undo();
    bool redo();
    bool canUndo() const { return undo_.canUndo(); }
    bool canRedo() const { return undo_.canRedo(); }
    std::size_t undoDepth() const { return undo_.undoDepth(); }

    // ---- Navigation -----------------------------------------------------
    std::vector<std::string> recentSearches(std::size_t limit = 10) const;
    std::optional<std::string> previousSearch();

    // ---- Introspection --------------------------------------------------
    std::size_t size() const { return store_->size(); }
    std::size_t senseCount() const;
    std::string backendName() const { return store_->backendName(); }
    CacheStats cacheStats() const { return cache_.stats(); }
    std::size_t cacheSize() const { return cache_.size(); }
    std::size_t cacheCapacity() const { return cache_.capacity(); }

    /// Most searched headwords, descending by count (ties by headword).
    std::vector<std::pair<std::string, std::size_t>> topSearched(std::size_t limit = 10) const;

    /// Materialises every entry in ascending headword order.
    std::vector<Entry> snapshot() const;

    // ---- Back-end strategy ----------------------------------------------
    /// Rebuilds all indexes on top of a new (empty) back end.  Undo history is
    /// cleared because its records refer to the previous structure's state.
    void switchBackend(std::unique_ptr<IDictionary> store);

    // ---- Persistence ----------------------------------------------------
    void loadFromFile(const std::string& path);
    void saveToFile(const std::string& path) const;
    void loadCounts(const std::string& path);
    void saveCounts(const std::string& path) const;

private:
    static std::string normalizeKey(const std::string& headword);
    static void validateEntry(const Entry& entry);

    // Primitives used by public operations and by undo/redo.  They never record
    // history themselves, which avoids infinite recursion in undo().
    void applyAdd(const Entry& entry);
    void applyRemove(const std::string& headword);
    void applyUpdate(const Entry& entry);

    void indexEntry(const Entry& entry);
    void unindexEntry(const Entry& entry);
    void rebuildAuxiliaryIndexes();

    std::unique_ptr<IDictionary> store_;
    TrieIndex trie_;
    std::unordered_map<std::string, std::vector<std::string>> reverseIndex_;
    LruCache<std::string, Entry> cache_;
    UndoManager undo_;
    SearchHistory history_;
    std::unordered_map<std::string, std::size_t> searchCounts_;
};

/// Factory helper so the CLI does not need to know concrete class names.
std::unique_ptr<IDictionary> makeBackend(const std::string& name);

}  // namespace dictionary
