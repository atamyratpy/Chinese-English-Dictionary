// DictionaryService.cpp
// Application facade implementation.

#include "dictionary/DictionaryService.hpp"

#include <algorithm>
#include <functional>
#include <queue>

#include "dictionary/BstDictionary.hpp"
#include "dictionary/CsvStorage.hpp"
#include "dictionary/HashDictionary.hpp"
#include "dictionary/TextUtils.hpp"

using namespace std;

namespace dictionary {

DictionaryService::DictionaryService(unique_ptr<IDictionary> store,
                                     size_t cacheCapacity)
    : store_(move(store)), cache_(cacheCapacity) {
    if (!store_) {
        throw ValidationError("DictionaryService requires a non-null back end");
    }
}

string DictionaryService::normalizeKey(const string& headword) {
    return text::normalizeHeadword(headword);
}

void DictionaryService::validateEntry(const Entry& entry) {
    if (entry.headword.empty()) {
        throw ValidationError("headword must not be empty");
    }
    if (entry.senses.empty()) {
        throw ValidationError("entry '" + entry.headword + "' has no senses");
    }
    for (const Sense& sense : entry.senses) {
        if (sense.chinese.empty()) {
            throw ValidationError("entry '" + entry.headword + "' has a sense without a Chinese meaning");
        }
    }
}

void DictionaryService::indexEntry(const Entry& entry) {
    for (const Sense& sense : entry.senses) {
        const string key = text::normalizeChinese(sense.chinese);
        if (key.empty()) {
            continue;
        }
        auto& bucket = reverseIndex_[key];
        if (find(bucket.begin(), bucket.end(), entry.headword) == bucket.end()) {
            bucket.push_back(entry.headword);
        }
    }
}

void DictionaryService::unindexEntry(const Entry& entry) {
    for (const Sense& sense : entry.senses) {
        const string key = text::normalizeChinese(sense.chinese);
        auto bucket = reverseIndex_.find(key);
        if (bucket == reverseIndex_.end()) {
            continue;
        }
        auto& headwords = bucket->second;
        headwords.erase(remove(headwords.begin(), headwords.end(), entry.headword),
                        headwords.end());
        if (headwords.empty()) {
            reverseIndex_.erase(bucket);
        }
    }
}

void DictionaryService::applyAdd(const Entry& entry) {
    if (!store_->insert(entry)) {
        return;  // defensive: caller already checked duplicates
    }
    trie_.insert(entry.headword);
    indexEntry(entry);
    cache_.erase(entry.headword);
}

void DictionaryService::applyRemove(const string& headword) {
    const optional<Entry> existing = store_->find(headword);
    if (!existing) {
        return;
    }
    unindexEntry(*existing);
    trie_.erase(headword);
    cache_.erase(headword);
    store_->erase(headword);
}

void DictionaryService::applyUpdate(const Entry& entry) {
    const optional<Entry> existing = store_->find(entry.headword);
    if (!existing) {
        return;
    }
    unindexEntry(*existing);
    store_->update(entry);
    trie_.insert(entry.headword);  // no-op when the key is already indexed
    indexEntry(entry);
    cache_.erase(entry.headword);
}

bool DictionaryService::addEntry(const Entry& entry) {
    Entry candidate = entry;
    candidate.headword = normalizeKey(entry.headword);
    for (Sense& sense : candidate.senses) {
        sense.partOfSpeech = text::trim(sense.partOfSpeech);
        sense.chinese = text::trim(sense.chinese);
        sense.example = text::trim(sense.example);
    }
    validateEntry(candidate);

    if (store_->contains(candidate.headword)) {
        return false;
    }
    applyAdd(candidate);

    EditRecord record;
    record.kind = EditKind::Add;
    record.payload = candidate;
    undo_.record(move(record));
    return true;
}

bool DictionaryService::updateEntry(const Entry& entry) {
    Entry candidate = entry;
    candidate.headword = normalizeKey(entry.headword);
    for (Sense& sense : candidate.senses) {
        sense.partOfSpeech = text::trim(sense.partOfSpeech);
        sense.chinese = text::trim(sense.chinese);
        sense.example = text::trim(sense.example);
    }
    validateEntry(candidate);

    const optional<Entry> existing = store_->find(candidate.headword);
    if (!existing) {
        return false;
    }
    applyUpdate(candidate);

    EditRecord record;
    record.kind = EditKind::Update;
    record.payload = candidate;
    record.previous = *existing;
    undo_.record(move(record));
    return true;
}

bool DictionaryService::removeEntry(const string& headword) {
    const string key = normalizeKey(headword);
    const optional<Entry> existing = store_->find(key);
    if (!existing) {
        return false;
    }
    applyRemove(key);

    EditRecord record;
    record.kind = EditKind::Remove;
    record.payload = *existing;
    undo_.record(move(record));
    return true;
}

void DictionaryService::clear() {
    store_->clear();
    trie_.clear();
    reverseIndex_.clear();
    cache_.clear();
    undo_.clear();
    history_.clear();
    searchCounts_.clear();
}

optional<Entry> DictionaryService::lookup(const string& headword) {
    const string key = normalizeKey(headword);
    if (key.empty()) {
        return nullopt;
    }

    const optional<Entry> cached = cache_.get(key);
    if (cached) {
        history_.push(key);
        ++searchCounts_[key];
        return cached;
    }

    const optional<Entry> found = store_->find(key);
    if (!found) {
        return nullopt;
    }
    cache_.put(key, *found);
    history_.push(key);
    ++searchCounts_[key];
    return found;
}

optional<Entry> DictionaryService::peekEntry(const string& headword) const {
    const string key = normalizeKey(headword);
    if (key.empty()) {
        return nullopt;
    }
    return store_->find(key);
}

bool DictionaryService::contains(const string& headword) const {
    const string key = normalizeKey(headword);
    return !key.empty() && store_->contains(key);
}

vector<string> DictionaryService::reverseLookup(const string& chinese,
                                                         size_t limit) const {
    const string query = text::normalizeChinese(chinese);
    vector<string> result;
    if (query.empty() || limit == 0) {
        return result;
    }

    // 1. Exact bucket: O(1) average and the most precise answer.
    auto exact = reverseIndex_.find(query);
    if (exact != reverseIndex_.end()) {
        result.insert(result.end(), exact->second.begin(), exact->second.end());
        sort(result.begin(), result.end());
        if (result.size() > limit) {
            result.resize(limit);
        }
        return result;
    }

    // 2. Substring fallback ("放弃" should also find "放弃；抛弃"): O(k) over
    //    distinct Chinese meanings.  Only used when the exact bucket is empty.
    for (const auto& pair : reverseIndex_) {
        if (pair.first.find(query) != string::npos) {
            result.insert(result.end(), pair.second.begin(), pair.second.end());
        }
    }
    sort(result.begin(), result.end());
    result.erase(unique(result.begin(), result.end()), result.end());
    if (result.size() > limit) {
        result.resize(limit);
    }
    return result;
}

vector<string> DictionaryService::suggest(const string& prefix,
                                                    size_t limit) const {
    const string normalized = text::normalizeHeadword(prefix);
    if (normalized.empty()) {
        return {};
    }
    return trie_.complete(normalized, limit);
}

vector<Entry> DictionaryService::prefixEntries(const string& prefix,
                                                    size_t limit) const {
    return store_->prefix(text::normalizeHeadword(prefix), limit);
}

vector<string> DictionaryService::fuzzySearch(const string& headword,
                                                        size_t maxDistance,
                                                        size_t limit) const {
    const string target = normalizeKey(headword);
    if (target.empty() || limit == 0) {
        return {};
    }

    vector<pair<size_t, string>> matches;
    const size_t targetLength = text::utf8Length(target);
    for (const string& key : store_->keys()) {
        const size_t keyLength = text::utf8Length(key);
        // Length difference alone already exceeds the budget: skip the O(n*m)
        // dynamic programming for this candidate.
        const size_t lengthGap = targetLength > keyLength ? targetLength - keyLength
                                                               : keyLength - targetLength;
        if (lengthGap > maxDistance) {
            continue;
        }
        const size_t distance = text::levenshtein(target, key);
        if (distance <= maxDistance) {
            matches.emplace_back(distance, key);
        }
    }

    sort(matches.begin(), matches.end(),
              [](const auto& lhs, const auto& rhs) {
                  if (lhs.first != rhs.first) {
                      return lhs.first < rhs.first;  // closest match first
                  }
                  return lhs.second < rhs.second;
              });

    vector<string> result;
    for (const auto& match : matches) {
        if (result.size() >= limit) {
            break;
        }
        result.push_back(match.second);
    }
    return result;
}

bool DictionaryService::undo() {
    EditRecord record;
    if (!undo_.undo(record)) {
        return false;
    }
    switch (record.kind) {
        case EditKind::Add:
            applyRemove(record.payload.headword);
            break;
        case EditKind::Remove:
            applyAdd(record.payload);
            break;
        case EditKind::Update:
            applyUpdate(record.previous);
            break;
    }
    return true;
}

bool DictionaryService::redo() {
    EditRecord record;
    if (!undo_.redo(record)) {
        return false;
    }
    switch (record.kind) {
        case EditKind::Add:
            applyAdd(record.payload);
            break;
        case EditKind::Remove:
            applyRemove(record.payload.headword);
            break;
        case EditKind::Update:
            applyUpdate(record.payload);
            break;
    }
    return true;
}

vector<string> DictionaryService::recentSearches(size_t limit) const {
    return history_.recent(limit);
}

optional<string> DictionaryService::previousSearch() {
    string previous;
    if (!history_.pop(previous)) {
        return nullopt;
    }
    return previous;
}

size_t DictionaryService::senseCount() const {
    size_t total = 0;
    for (const string& key : store_->keys()) {
        const optional<Entry> entry = store_->find(key);
        if (entry) {
            total += entry->senses.size();
        }
    }
    return total;
}

vector<pair<string, size_t>> DictionaryService::topSearched(
    size_t limit) const {
    vector<pair<string, size_t>> result;
    if (limit == 0) {
        return result;
    }

    // Bounded min-heap: O(k log limit) time, O(limit) memory.
    using HeapItem = pair<size_t, string>;  // (count, headword)
    priority_queue<HeapItem, vector<HeapItem>, greater<HeapItem>> heap;
    for (const auto& pair : searchCounts_) {
        if (pair.second == 0 || !store_->contains(pair.first)) {
            continue;  // ignore counters left behind by deleted entries
        }
        heap.emplace(pair.second, pair.first);
        if (heap.size() > limit) {
            heap.pop();
        }
    }

    result.reserve(heap.size());
    while (!heap.empty()) {
        result.emplace_back(heap.top().second, heap.top().first);
        heap.pop();
    }
    sort(result.begin(), result.end(),
              [](const auto& lhs, const auto& rhs) {
                  if (lhs.second != rhs.second) {
                      return lhs.second > rhs.second;  // largest count first
                  }
                  return lhs.first < rhs.first;
              });
    return result;
}

vector<Entry> DictionaryService::snapshot() const {
    vector<Entry> entries;
    const vector<string> keys = store_->keys();
    entries.reserve(keys.size());
    for (const string& key : keys) {
        const optional<Entry> entry = store_->find(key);
        if (entry) {
            entries.push_back(*entry);
        }
    }
    return entries;
}

void DictionaryService::switchBackend(unique_ptr<IDictionary> store) {
    if (!store) {
        throw ValidationError("switchBackend requires a non-null back end");
    }
    const vector<Entry> entries = snapshot();

    store_ = move(store);
    trie_.clear();
    reverseIndex_.clear();
    cache_.clear();
    undo_.clear();  // records reference the previous back end

    for (const Entry& entry : entries) {
        if (store_->insert(entry)) {
            trie_.insert(entry.headword);
            indexEntry(entry);
        }
    }
}

void DictionaryService::rebuildAuxiliaryIndexes() {
    trie_.clear();
    reverseIndex_.clear();
    cache_.clear();
    for (const string& key : store_->keys()) {
        const optional<Entry> entry = store_->find(key);
        if (entry) {
            trie_.insert(entry->headword);
            indexEntry(*entry);
        }
    }
}

void DictionaryService::loadFromFile(const string& path) {
    const vector<Entry> entries = CsvStorage::load(path);
    clear();
    store_->clear();
    for (const Entry& entry : entries) {
        if (!store_->insert(entry)) {
            throw StorageError("duplicate headword after load: " + entry.headword);
        }
    }
    rebuildAuxiliaryIndexes();
}

void DictionaryService::saveToFile(const string& path) const {
    CsvStorage::save(snapshot(), path);
}

void DictionaryService::loadCounts(const string& path) {
    const auto loaded = CsvStorage::loadCounts(path);
    for (const auto& pair : loaded) {
        searchCounts_[pair.first] += pair.second;
    }
}

void DictionaryService::saveCounts(const string& path) const {
    CsvStorage::saveCounts(searchCounts_, path);
}

unique_ptr<IDictionary> makeBackend(const string& name) {
    const string normalized = text::toLowerAscii(text::trim(name));
    if (normalized == "bst" || normalized == "tree" || normalized == "binarysearchtree") {
        return make_unique<BstDictionary>();
    }
    return make_unique<HashDictionary>();
}

}  // namespace dictionary
