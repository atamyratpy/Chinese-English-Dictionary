// Benchmark.cpp
// Timing helper and the hash-vs-BST comparison.

#include "dictionary/Benchmark.hpp"

#include <chrono>
#include <memory>

#include "dictionary/BstDictionary.hpp"
#include "dictionary/HashDictionary.hpp"

using namespace std;

namespace dictionary {
namespace {

volatile size_t g_benchmarkSink = 0;  // defeats dead-code elimination

template <typename Callable>
double timeMilliseconds(Callable&& callable) {
    const auto start = chrono::steady_clock::now();
    callable();
    const auto finish = chrono::steady_clock::now();
    return chrono::duration<double, milli>(finish - start).count();
}

}  // namespace

BenchmarkResult runBenchmark(const vector<Entry>& sample,
                              size_t lookupIterations,
                              size_t prefixIterations,
                              const string& prefix) {
    BenchmarkResult result;
    result.entries = sample.size();
    if (sample.empty()) {
        return result;
    }
    result.lookupIterations = lookupIterations;
    result.prefixIterations = prefixIterations;

    HashDictionary hashStore;
    BstDictionary bstStore;

    result.hashBuildMs = timeMilliseconds([&] {
        hashStore.reserve(sample.size());
        for (const Entry& entry : sample) {
            hashStore.insert(entry);
        }
    });
    result.bstBuildMs = timeMilliseconds([&] {
        for (const Entry& entry : sample) {
            bstStore.insert(entry);
        }
    });
    result.bstHeight = bstStore.height();

    vector<string> keys;
    keys.reserve(sample.size());
    for (const Entry& entry : sample) {
        keys.push_back(entry.headword);
    }
    size_t sink = 0;

    result.hashLookupMs = timeMilliseconds([&] {
        for (size_t i = 0; i < lookupIterations; ++i) {
            const auto found = hashStore.find(keys[i % keys.size()]);
            if (found) {
                sink += found->senses.size();
            }
        }
    });
    result.bstLookupMs = timeMilliseconds([&] {
        for (size_t i = 0; i < lookupIterations; ++i) {
            const auto found = bstStore.find(keys[i % keys.size()]);
            if (found) {
                sink += found->senses.size();
            }
        }
    });

    const size_t limit = sample.size();  // 0 has "no results" semantics
    result.hashPrefixMs = timeMilliseconds([&] {
        for (size_t i = 0; i < prefixIterations; ++i) {
            sink += hashStore.prefix(prefix, limit).size();
        }
    });
    result.bstPrefixMs = timeMilliseconds([&] {
        for (size_t i = 0; i < prefixIterations; ++i) {
            sink += bstStore.prefix(prefix, limit).size();
        }
    });
    result.hashPrefixMatches = hashStore.prefix(prefix, limit).size();
    result.bstPrefixMatches = bstStore.prefix(prefix, limit).size();

    g_benchmarkSink = sink;  // keep all measured work observable
    return result;
}

}  // namespace dictionary
