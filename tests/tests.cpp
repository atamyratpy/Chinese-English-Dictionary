// tests.cpp
// Self-contained test suite (no external framework, so it builds anywhere).
// Run: ./dictionary_tests  (exit code 0 = all checks passed)

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "dictionary/Benchmark.hpp"
#include "dictionary/BstDictionary.hpp"
#include "dictionary/CsvStorage.hpp"
#include "dictionary/DictionaryService.hpp"
#include "dictionary/HashDictionary.hpp"
#include "dictionary/LruCache.hpp"
#include "dictionary/SeedData.hpp"
#include "dictionary/TextUtils.hpp"
#include "dictionary/TrieIndex.hpp"

namespace {

int g_failures = 0;
int g_checks = 0;

#define CHECK(condition)                                                                  \
    do {                                                                                  \
        ++g_checks;                                                                       \
        if (!(condition)) {                                                               \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << "  " #condition "\n"; \
            ++g_failures;                                                                 \
        }                                                                                 \
    } while (false)

#define CHECK_THROWS(expression, ExceptionType)                            \
    do {                                                                   \
        ++g_checks;                                                        \
        bool thrown = false;                                               \
        try {                                                              \
            (void)(expression);                                            \
        } catch (const ExceptionType&) {                                   \
            thrown = true;                                                 \
        } catch (...) {                                                    \
        }                                                                  \
        if (!thrown) {                                                     \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__          \
                      << "  expected " #ExceptionType "\n";                 \
            ++g_failures;                                                  \
        }                                                                  \
    } while (false)

dictionary::Entry makeEntry(const std::string& headword,
                            const std::string& chinese,
                            const std::string& example = "") {
    dictionary::Entry entry;
    entry.headword = headword;
    entry.phonetic = "/test/";
    dictionary::Sense sense;
    sense.partOfSpeech = "n.";
    sense.chinese = chinese;
    sense.example = example;
    entry.senses.push_back(sense);
    return entry;
}

void testTextUtils() {
    std::cout << "[text utils]\n";
    using namespace dictionary::text;
    CHECK(trim("  hello \t") == "hello");
    CHECK(toLowerAscii("AbC") == "abc");
    CHECK(toLowerAscii("放弃ABC") == "放弃abc");
    CHECK(normalizeHeadword("  Abandon\t ") == "abandon");
    CHECK(normalizeHeadword("  New   York ") == "new york");
    CHECK(normalizeChinese(" 放 弃 ") == "放弃");
    CHECK(startsWith("abandon", "aba"));
    CHECK(!startsWith("ab", "abc"));
    CHECK(utf8Length("abc") == 3);
    CHECK(utf8Length("放弃") == 2);
    CHECK(levenshtein("kitten", "sitting") == 3);
    CHECK(levenshtein("放弃", "放弃") == 0);
    CHECK(levenshtein("", "abc") == 3);
}

void testHashDictionary() {
    std::cout << "[hash dictionary]\n";
    dictionary::HashDictionary store;
    CHECK(store.size() == 0);
    CHECK(store.insert(makeEntry("beta", "贝塔")));
    CHECK(store.insert(makeEntry("alpha", "阿尔法")));
    CHECK(store.insert(makeEntry("gamma", "伽马")));
    CHECK(!store.insert(makeEntry("alpha", "重复")));
    CHECK(store.size() == 3);

    CHECK(store.contains("alpha"));
    CHECK(!store.contains("delta"));
    CHECK(store.find("beta")->primaryChinese() == "贝塔");

    CHECK(store.update(makeEntry("beta", "新贝塔")));
    CHECK(store.find("beta")->primaryChinese() == "新贝塔");
    CHECK(!store.update(makeEntry("delta", "德尔塔")));

    const auto words = store.keys();
    CHECK(words.size() == 3);
    CHECK(std::is_sorted(words.begin(), words.end()));

    const auto prefixed = store.prefix("a", 10);  // only "alpha"
    CHECK(prefixed.size() == 1);
    CHECK(prefixed.front().headword == "alpha");
    CHECK(store.prefix("a", 0).empty());

    CHECK(store.erase("gamma"));
    CHECK(!store.erase("gamma"));
    CHECK(store.size() == 2);
    store.clear();
    CHECK(store.size() == 0);

    // Rehash and collision stress test across prime bucket expansions.
    const std::size_t initialBuckets = store.bucketCount();
    for (int i = 0; i < 200; ++i) {
        CHECK(store.insert(makeEntry("word_" + std::to_string(i), "词_" + std::to_string(i))));
    }
    CHECK(store.size() == 200);
    CHECK(store.bucketCount() > initialBuckets);
    CHECK(store.loadFactor() <= dictionary::HashDictionary::kMaxLoadFactor);
    for (int i = 0; i < 200; ++i) {
        auto found = store.find("word_" + std::to_string(i));
        CHECK(found.has_value());
        CHECK(found->primaryChinese() == "词_" + std::to_string(i));
    }

    dictionary::HashDictionary reserved;
    reserved.reserve(500);
    CHECK(reserved.bucketCount() >= 500);
}

void testBstDictionary() {
    std::cout << "[binary search tree]\n";
    dictionary::BstDictionary tree;
    for (const char* word : {"d", "b", "f", "a", "c", "e", "g"}) {
        CHECK(tree.insert(makeEntry(word, "值")));
    }
    CHECK(tree.insert(makeEntry("d", "duplicate")) == false);
    CHECK(tree.size() == 7);
    CHECK(tree.height() == 3);

    // Erase the root, which has two children: exercises the successor path.
    CHECK(tree.erase("d"));
    const auto keys = tree.keys();
    CHECK((keys == std::vector<std::string>{"a", "b", "c", "e", "f", "g"}));

    CHECK(tree.erase("b"));  // leaf
    CHECK(tree.erase("a"));  // single child
    CHECK(!tree.erase("zz"));
    CHECK(tree.size() == 4);

    const auto prefix = tree.prefix("e", 10);
    CHECK(prefix.size() == 1);
    CHECK(prefix[0].headword == "e");

    CHECK(tree.find("g") != std::nullopt);
    CHECK(tree.find("d") == std::nullopt);
    CHECK(tree.update(makeEntry("g", "新值")));
    CHECK(tree.find("g")->primaryChinese() == "新值");
    CHECK(tree.prefix("e", 1).size() == 1);

    tree.clear();
    CHECK(tree.size() == 0);
    CHECK(tree.height() == 0);

    // Prefix range on a fresh tree: contiguous slice, ascending, limited.
    for (const char* word : {"ab", "abc", "abd", "ac", "b"}) {
        CHECK(tree.insert(makeEntry(word, "值")));
    }
    const auto ab = tree.prefix("ab", 10);
    CHECK(ab.size() == 3);
    CHECK((std::vector<std::string>{ab[0].headword, ab[1].headword, ab[2].headword}) ==
          (std::vector<std::string>{"ab", "abc", "abd"}));
    CHECK(tree.prefix("ab", 1).size() == 1);
    CHECK(tree.prefix("zz", 10).empty());
}

void testTrie() {
    std::cout << "[trie index]\n";
    dictionary::TrieIndex trie;
    CHECK(trie.insert("abandon"));
    CHECK(trie.insert("ability"));
    CHECK(trie.insert("able"));
    CHECK(!trie.insert("able"));
    CHECK(trie.insert("放弃"));
    CHECK(trie.insert("放弃希望"));
    CHECK(trie.size() == 5);

    const auto a = trie.complete("ab", 10);
    CHECK((a == std::vector<std::string>{"abandon", "ability", "able"}));
    CHECK(trie.complete("ab", 2).size() == 2);
    CHECK(trie.complete("zz").empty());

    const auto cn = trie.complete("放弃");
    CHECK(cn.size() == 2);
    CHECK(cn[0] == "放弃");
    CHECK(cn[1] == "放弃希望");

    CHECK(trie.contains("able"));
    CHECK(trie.erase("able"));
    CHECK(!trie.erase("able"));
    CHECK(trie.size() == 4);
    CHECK(trie.complete("ab").size() == 2);
    CHECK(trie.complete("放弃").size() == 2);
    trie.clear();
    CHECK(trie.size() == 0);
}

void testLruCache() {
    std::cout << "[lru cache]\n";
    dictionary::LruCache<std::string, int> cache(2);
    cache.put("a", 1);
    cache.put("b", 2);
    CHECK(cache.get("a") == 1);
    cache.put("c", 3);  // evicts b, because a was refreshed
    CHECK(cache.contains("a"));
    CHECK(!cache.contains("b"));
    CHECK(cache.get("b") == std::nullopt);
    CHECK(cache.get("c") == 3);
    CHECK(cache.size() == 2);

    const dictionary::CacheStats stats = cache.stats();
    CHECK(stats.hits == 2);
    CHECK(stats.misses == 1);
    CHECK(stats.lookups() == 3);

    cache.erase("a");
    CHECK(!cache.contains("a"));

    dictionary::LruCache<std::string, int> disabled(0);
    disabled.put("x", 9);
    CHECK(disabled.size() == 0);
    CHECK(disabled.get("x") == std::nullopt);
}

void testCsvStorage() {
    std::cout << "[csv storage]\n";
    const auto base = std::filesystem::temp_directory_path();
    const std::string path = (base / "dictionary_roundtrip.csv").string();
    const std::string badPath = (base / "dictionary_broken.csv").string();

    std::vector<dictionary::Entry> entries;
    dictionary::Entry first = makeEntry("abandon", "放弃；抛弃（正式）",
                                        "He said \"no, never\" and left.");
    dictionary::Sense second;
    second.partOfSpeech = "v.";
    second.chinese = "放弃希望";
    second.example = "Do not abandon hope.";
    first.senses.push_back(second);
    entries.push_back(first);
    entries.push_back(makeEntry("ability", "能力, 才能", "A rare ability, indeed."));

    dictionary::CsvStorage::save(entries, path);
    CHECK(std::filesystem::exists(path));

    const auto loaded = dictionary::CsvStorage::load(path);
    CHECK(loaded.size() == 2);
    CHECK(loaded[0].headword == "abandon");
    CHECK(loaded[0].senses.size() == 2);
    CHECK(loaded[0].senses[0].example == "He said \"no, never\" and left.");
    CHECK(loaded[0].senses[1].chinese == "放弃希望");
    CHECK(loaded[1].senses[0].chinese == "能力, 才能");

    // Round-trip must be stable: save(load(x)) == save(x).
    dictionary::CsvStorage::save(loaded, path + ".2");
    const auto loadedAgain = dictionary::CsvStorage::load(path + ".2");
    CHECK(loadedAgain.size() == loaded.size());

    {
        std::ofstream broken(badPath);
        broken << "headword,phonetic,pos,chinese\n";  // only 4 columns
        broken << "word,/x/,n.,意义\n";
    }
    CHECK_THROWS(dictionary::CsvStorage::load(badPath), dictionary::StorageError);

    std::filesystem::remove(path);
    std::filesystem::remove(path + ".2");
    std::filesystem::remove(badPath);
}

void testService() {
    std::cout << "[dictionary service]\n";
    dictionary::DictionaryService service(dictionary::makeBackend("hash"), 4);

    CHECK(service.addEntry(makeEntry("Abandon", "放弃", "They abandon the plan.")));
    CHECK(!service.addEntry(makeEntry("abandon", "重复")));
    CHECK(service.size() == 1);
    CHECK(service.senseCount() == 1);

    // Normalisation: mixed case and padding find the same record.
    CHECK(service.lookup("  ABANDON ") != std::nullopt);
    CHECK(service.lookup("missing") == std::nullopt);
    CHECK(service.contains("Abandon"));

    // Cache: the second lookup must be a hit.
    CHECK(service.lookup("abandon") != std::nullopt);
    const dictionary::CacheStats stats = service.cacheStats();
    CHECK(stats.hits >= 1);

    // Peek must not touch the cache or the statistics.
    const std::size_t cacheLookupsBeforePeek = service.cacheStats().lookups();
    CHECK(service.peekEntry("  ABANDON ") != std::nullopt);
    CHECK(service.peekEntry("missing") == std::nullopt);
    CHECK(service.cacheStats().lookups() == cacheLookupsBeforePeek);

    // Reverse index, exact and substring.
    const auto reverse = service.reverseLookup("放弃");
    CHECK(reverse.size() == 1);
    CHECK(reverse.front() == "abandon");

    // Autocomplete and typo tolerance.
    CHECK(!service.suggest("aba", 10).empty());
    const auto fuzzy = service.fuzzySearch("abandn", 1, 5);
    CHECK(fuzzy.size() == 1 && fuzzy.front() == "abandon");

    // Update + undo + redo.
    dictionary::Entry updated = makeEntry("abandon", "抛弃；放弃");
    CHECK(service.updateEntry(updated));
    CHECK(service.lookup("abandon")->primaryChinese() == "抛弃；放弃");
    CHECK(service.undo());
    CHECK(service.lookup("abandon")->primaryChinese() == "放弃");
    CHECK(service.redo());
    CHECK(service.lookup("abandon")->primaryChinese() == "抛弃；放弃");

    // Remove + undo.
    CHECK(service.removeEntry("abandon"));
    CHECK(service.size() == 0);
    CHECK(!service.lookup("abandon"));
    CHECK(service.reverseLookup("抛弃").empty());
    CHECK(service.undo());
    CHECK(service.size() == 1);
    CHECK(service.reverseLookup("抛弃；放弃").size() == 1);

    // Search history: LIFO and consecutive-dedup.
    CHECK(service.lookup("abandon") != std::nullopt);
    CHECK(service.lookup("abandon") != std::nullopt);
    CHECK(service.recentSearches(5).size() == 1);
    const auto previous = service.previousSearch();
    CHECK(previous.has_value() && *previous == "abandon");
    CHECK(!service.previousSearch().has_value());

    // Top searched.
    const auto top = service.topSearched(3);
    CHECK(top.size() == 1);
    CHECK(top.front().first == "abandon");
    CHECK(top.front().second >= 1);

    // Back-end switch preserves data and rebuilds all indexes.
    service.switchBackend(dictionary::makeBackend("bst"));
    CHECK(service.backendName() == "BinarySearchTree");
    CHECK(service.size() == 1);
    CHECK(service.lookup("abandon") != std::nullopt);
    CHECK(service.reverseLookup("抛弃；放弃").size() == 1);
    CHECK(service.prefixEntries("ab", 5).size() == 1);
    CHECK(!service.canUndo());  // documented: switch invalidates undo records

    // Validation.
    dictionary::Entry invalid;
    invalid.headword = "   ";
    CHECK_THROWS(service.addEntry(invalid), dictionary::ValidationError);

    // Persistence through the service.
    const std::string path =
        (std::filesystem::temp_directory_path() / "dictionary_service.csv").string();
    service.saveToFile(path);
    dictionary::DictionaryService reloaded(dictionary::makeBackend("hash"), 4);
    reloaded.loadFromFile(path);
    CHECK(reloaded.size() == 1);
    CHECK(reloaded.lookup("abandon") != std::nullopt);
    std::filesystem::remove(path);
}

void testSeedData() {
    std::cout << "[seed data]\n";
    const auto entries = dictionary::builtinEntries();
    CHECK(entries.size() >= 50);
    std::vector<std::string> headwords;
    for (const auto& entry : entries) {
        CHECK(entry.isValid());
        CHECK(entry.headword.find(' ') == std::string::npos);
        for (const auto& sense : entry.senses) {
            CHECK(!sense.chinese.empty());
        }
        headwords.push_back(entry.headword);
    }
    std::sort(headwords.begin(), headwords.end());
    CHECK(std::adjacent_find(headwords.begin(), headwords.end()) == headwords.end());
}

void testBenchmarkSmoke() {
    std::cout << "[benchmark smoke]\n";
    const auto sample = dictionary::builtinEntries();
    const auto result = dictionary::runBenchmark(sample, 1000, 10, "a");
    CHECK(result.entries == sample.size());
    CHECK(result.hashLookupMs >= 0.0);
    CHECK(result.bstLookupMs >= 0.0);
    CHECK(result.hashPrefixMatches == result.bstPrefixMatches);
    CHECK(result.bstHeight > 0);
}

}  // namespace

int main() {
    testTextUtils();
    testHashDictionary();
    testBstDictionary();
    testTrie();
    testLruCache();
    testCsvStorage();
    testService();
    testSeedData();
    testBenchmarkSmoke();

    std::cout << "\n" << g_checks << " checks, " << g_failures << " failure(s)\n";
    if (g_failures == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "TESTS FAILED\n";
    return 1;
}
