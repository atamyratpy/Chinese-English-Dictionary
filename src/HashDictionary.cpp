// HashDictionary.cpp
// Hand-written separate-chaining hash table implementation.

#include "dictionary/HashDictionary.hpp"

#include <algorithm>
#include <cmath>

#include "dictionary/TextUtils.hpp"

using namespace std;

namespace dictionary {
namespace {

bool isPrime(size_t n) noexcept {
    if (n < 2) {
        return false;
    }
    if (n == 2 || n == 3) {
        return true;
    }
    if (n % 2 == 0 || n % 3 == 0) {
        return false;
    }
    for (size_t i = 5; i * i <= n; i += 6) {
        if (n % i == 0 || n % (i + 2) == 0) {
            return false;
        }
    }
    return true;
}

size_t nextPrime(size_t n) noexcept {
    if (n <= 2) {
        return 2;
    }
    size_t candidate = (n % 2 == 0) ? n + 1 : n;
    while (!isPrime(candidate)) {
        candidate += 2;
    }
    return candidate;
}

}  // namespace

HashDictionary::HashDictionary() : buckets_(kInitialBuckets) {}

size_t HashDictionary::hashKey(const string& key) noexcept {
    // 64-bit FNV-1a (works cleanly on 32-bit and 64-bit size_t via truncation).
    size_t hash = static_cast<size_t>(14695981039346656037ULL);
    for (unsigned char ch : key) {
        hash ^= static_cast<size_t>(ch);
        hash *= static_cast<size_t>(1099511628211ULL);
    }
    return hash;
}

size_t HashDictionary::bucketIndex(const string& key) const noexcept {
    return hashKey(key) % buckets_.size();
}

void HashDictionary::rehash(size_t minBuckets) {
    const size_t newCap = nextPrime(max(minBuckets, kInitialBuckets));
    if (newCap <= buckets_.size()) {
        return;
    }
    vector<Chain> nextBuckets(newCap);
    for (auto& chain : buckets_) {
        while (!chain.empty()) {
            auto node = chain.begin();
            const size_t destIdx = hashKey(node->headword) % newCap;
            nextBuckets[destIdx].splice(nextBuckets[destIdx].end(), chain, node);
        }
    }
    buckets_.swap(nextBuckets);
}

bool HashDictionary::insert(const Entry& entry) {
    if (contains(entry.headword)) {
        return false;
    }
    if (static_cast<double>(size_ + 1) > static_cast<double>(buckets_.size()) * kMaxLoadFactor) {
        rehash(buckets_.size() * 2 + 1);
    }
    buckets_[bucketIndex(entry.headword)].push_back(entry);
    ++size_;
    return true;
}

bool HashDictionary::update(const Entry& entry) {
    auto& chain = buckets_[bucketIndex(entry.headword)];
    for (Entry& item : chain) {
        if (item.headword == entry.headword) {
            item = entry;  // overwrite all senses atomically from the caller's view
            return true;
        }
    }
    return false;
}

bool HashDictionary::erase(const string& headword) {
    auto& chain = buckets_[bucketIndex(headword)];
    for (auto it = chain.begin(); it != chain.end(); ++it) {
        if (it->headword == headword) {
            chain.erase(it);
            --size_;
            return true;
        }
    }
    return false;
}

optional<Entry> HashDictionary::find(const string& headword) const {
    const auto& chain = buckets_[bucketIndex(headword)];
    for (const Entry& item : chain) {
        if (item.headword == headword) {
            return item;
        }
    }
    return nullopt;
}

bool HashDictionary::contains(const string& headword) const {
    const auto& chain = buckets_[bucketIndex(headword)];
    for (const Entry& item : chain) {
        if (item.headword == headword) {
            return true;
        }
    }
    return false;
}

size_t HashDictionary::size() const noexcept {
    return size_;
}

void HashDictionary::clear() noexcept {
    // Keep the bucket array allocated, which makes "reload the same data" cheap.
    for (auto& chain : buckets_) {
        chain.clear();
    }
    size_ = 0;
}

vector<string> HashDictionary::keys() const {
    vector<string> result;
    result.reserve(size_);
    for (const auto& chain : buckets_) {
        for (const Entry& item : chain) {
            result.push_back(item.headword);
        }
    }
    sort(result.begin(), result.end());  // ordering is not free here
    return result;
}

vector<Entry> HashDictionary::prefix(const string& prefix, size_t limit) const {
    vector<Entry> matches;
    if (limit == 0) {
        return matches;
    }
    for (const auto& chain : buckets_) {
        for (const Entry& item : chain) {
            if (text::startsWith(item.headword, prefix)) {
                matches.push_back(item);
            }
        }
    }
    sort(matches.begin(), matches.end(),
         [](const Entry& lhs, const Entry& rhs) { return lhs.headword < rhs.headword; });
    if (matches.size() > limit) {
        matches.resize(limit);
    }
    return matches;
}

void HashDictionary::reserve(size_t entryCount) {
    const auto required = static_cast<size_t>(
        ceil(static_cast<double>(entryCount) / kMaxLoadFactor));
    if (required > buckets_.size()) {
        rehash(required);
    }
}

double HashDictionary::loadFactor() const noexcept {
    return buckets_.empty()
        ? 0.0
        : static_cast<double>(size_) / static_cast<double>(buckets_.size());
}

size_t HashDictionary::maxBucketLength() const noexcept {
    size_t best = 0;
    for (const auto& chain : buckets_) {
        best = max(best, chain.size());
    }
    return best;
}

}  // namespace dictionary
