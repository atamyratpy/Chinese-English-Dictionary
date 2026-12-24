// main.cpp
// Command-line interface for the Chinese-English dictionary system.
//
// The CLI is intentionally thin: every behaviour lives in DictionaryService,
// which keeps the UI replaceable (a future GUI or web API can reuse the same
// service).  Input handling is defensive: malformed numbers, missing fields
// and invalid entries produce messages instead of a crash.

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "dictionary/Benchmark.hpp"
#include "dictionary/CsvStorage.hpp"
#include "dictionary/DictionaryService.hpp"
#include "dictionary/SeedData.hpp"
#include "dictionary/TextUtils.hpp"

using namespace std;

namespace {

using dictionary::BenchmarkResult;
using dictionary::CacheStats;
using dictionary::DictionaryService;
using dictionary::Entry;
using dictionary::Sense;
using dictionary::ValidationError;
using dictionary::makeBackend;

/// Small interactive console application.
class ConsoleApp {
public:
    ConsoleApp(string dataDirectory, string backendName)
        : dataDirectory_(move(dataDirectory)),
          dictionaryPath_(dataDirectory_ + "/dictionary.csv"),
          countsPath_(dataDirectory_ + "/stats.csv"),
          savePath_(dictionaryPath_),
          countsSavePath_(countsPath_),
          service_(makeBackend(backendName), 128) {}

    int run() {
        prepareStorage();
        loadInitialContent();

        cout << "Chinese-English Dictionary (C++17)\n";
        cout << "Back end: " << service_.backendName() << ", entries: " << service_.size()
                  << "\nType a command number, 0 to exit, m for the menu.\n";
        printMenu();

        for (;;) {
            const string input = readLine("> ");
            if (input.empty()) {
                continue;
            }
            if (!handleCommand(input)) {
                break;
            }
        }
        persistOnExit();
        cout << "Goodbye.\n";
        return 0;
    }

private:
    // ---- startup / shutdown --------------------------------------------
    void prepareStorage() {
        error_code code;
        filesystem::create_directories(dataDirectory_, code);
        if (code) {
            cerr << "warning: cannot create data directory: " << code.message() << "\n";
        }
    }

    void loadInitialContent() {
        bool loaded = false;
        if (filesystem::exists(dictionaryPath_)) {
            try {
                service_.loadFromFile(dictionaryPath_);
                loaded = true;
            } catch (const exception& error) {
                // Never overwrite a file we could not parse: switch to a
                // separate recovery path so user data is preserved.
                cerr << "warning: " << error.what() << "\n";
                cerr << "warning: starting from built-in data; your existing file "
                             "will not be overwritten.\n";
                savePath_ = dataDirectory_ + "/dictionary.recovered.csv";
                countsSavePath_ = dataDirectory_ + "/stats.recovered.csv";
            }
        }

        if (!loaded && service_.size() == 0) {
            // Persist through the canonical writer, then load through the
            // canonical reader: the starter data is therefore exactly the
            // format the application produces, and loading is not undoable.
            const vector<Entry> seed = dictionary::builtinEntries();
            dictionary::CsvStorage::save(seed, savePath_);
            service_.loadFromFile(savePath_);
            cout << "Loaded built-in starter dictionary ("
                      << service_.size() << " entries).\n";
        }

        try {
            service_.loadCounts(countsPath_);
        } catch (const exception& error) {
            cerr << "warning: search statistics ignored: " << error.what() << "\n";
        }
    }

    void persistOnExit() {
        try {
            service_.saveToFile(savePath_);
            service_.saveCounts(countsSavePath_);
            cout << "Saved " << service_.size() << " entries to " << savePath_ << "\n";
        } catch (const exception& error) {
            cerr << "error: could not save dictionary: " << error.what() << "\n";
        }
    }

    // ---- input helpers --------------------------------------------------
    static string readLine(const string& prompt) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) {
            cout << "\n";
            return "";
        }
        return dictionary::text::trim(line);
    }

    static optional<long long> parseInteger(const string& text) {
        if (text.empty()) {
            return nullopt;
        }
        try {
            size_t consumed = 0;
            const long long value = stoll(text, &consumed);
            if (consumed != text.size()) {
                return nullopt;
            }
            return value;
        } catch (const exception&) {
            return nullopt;
        }
    }

    static size_t readCount(const string& prompt, size_t fallback) {
        const string text = readLine(prompt);
        if (text.empty()) {
            return fallback;
        }
        const auto value = parseInteger(text);
        if (!value || *value < 0) {
            cout << "Invalid number; using " << fallback << ".\n";
            return fallback;
        }
        return static_cast<size_t>(*value);
    }

    static string ask(const string& label, bool allowEmpty = false) {
        for (;;) {
            const string value = readLine(label);
            if (!value.empty() || allowEmpty) {
                return value;
            }
            cout << "This field cannot be empty.\n";
        }
    }

    // ---- printing -------------------------------------------------------
    static void printDivider() { cout << string(66, '-') << "\n"; }

    static pair<string, string> splitExample(const string& example) {
        const string sep = " | ";
        const auto pos = example.find(sep);
        if (pos == string::npos) {
            return {example, ""};
        }
        return {example.substr(0, pos), example.substr(pos + sep.size())};
    }

    static void printEntry(const Entry& entry, bool englishExampleFirst = false) {
        cout << entry.headword;
        if (!entry.phonetic.empty()) {
            cout << "  " << entry.phonetic;
        }
        cout << "\n";
        for (size_t i = 0; i < entry.senses.size(); ++i) {
            const Sense& sense = entry.senses[i];
            cout << "  " << (i + 1) << ". ";
            if (!sense.partOfSpeech.empty()) {
                cout << sense.partOfSpeech << " ";
            }
            cout << sense.chinese << "\n";
            if (!sense.example.empty()) {
                const auto [enEx, zhEx] = splitExample(sense.example);
                if (englishExampleFirst) {
                    if (!enEx.empty()) {
                        cout << "     e.g.  " << enEx << "\n";
                    }
                    if (!zhEx.empty()) {
                        cout << "     例句: " << zhEx << "\n";
                    }
                } else {
                    if (!zhEx.empty()) {
                        cout << "     例句: " << zhEx << "\n";
                    }
                    if (!enEx.empty()) {
                        cout << "     e.g.  " << enEx << "\n";
                    }
                }
            }
        }
    }

    static void printMenu() {
        cout << "\n"
                  << "1  Add entry             2  Update entry        3  Delete entry\n"
                  << "4  Search EN -> ZH       5  Search ZH -> EN      6  Autocomplete\n"
                  << "7  Prefix via back end   8  Fuzzy search         9  Undo last edit\n"
                  << "10 Redo                  11 Recent searches      12 Back to previous\n"
                  << "13 Statistics & top      14 List headwords       15 Switch back end\n"
                  << "16 Benchmark             17 Save now             18 Load from file\n"
                  << "0  Exit\n";
    }

    // ---- command dispatch ----------------------------------------------
    bool handleCommand(const string& input) {
        if (input == "m" || input == "menu") {
            printMenu();
            return true;
        }
        const auto command = parseInteger(input);
        if (!command) {
            cout << "Unknown command: '" << input << "'. Enter a number from the menu.\n";
            return true;
        }
        try {
            switch (*command) {
                case 0:
                    return false;
                case 1:
                    addEntryFlow();
                    break;
                case 2:
                    updateEntryFlow();
                    break;
                case 3:
                    deleteEntryFlow();
                    break;
                case 4:
                    searchEnglishFlow();
                    break;
                case 5:
                    searchChineseFlow();
                    break;
                case 6:
                    suggestFlow();
                    break;
                case 7:
                    prefixFlow();
                    break;
                case 8:
                    fuzzyFlow();
                    break;
                case 9:
                    undoFlow();
                    break;
                case 10:
                    redoFlow();
                    break;
                case 11:
                    historyFlow();
                    break;
                case 12:
                    backFlow();
                    break;
                case 13:
                    statisticsFlow();
                    break;
                case 14:
                    listFlow();
                    break;
                case 15:
                    switchBackendFlow();
                    break;
                case 16:
                    benchmarkFlow();
                    break;
                case 17:
                    saveFlow();
                    break;
                case 18:
                    loadFlow();
                    break;
                default:
                    cout << "No such command: " << *command << "\n";
                    break;
            }
        } catch (const ValidationError& error) {
            cout << "Invalid data: " << error.what() << "\n";
        } catch (const dictionary::StorageError& error) {
            cout << "Storage problem: " << error.what() << "\n";
        } catch (const dictionary::DictionaryError& error) {
            cout << "Error: " << error.what() << "\n";
        }
        return true;
    }

    // ---- entry editing --------------------------------------------------
    Entry promptEntry(const string& initialHeadword = "") {
        Entry entry;
        entry.headword = initialHeadword.empty() ? ask("Headword (English): ")
                                                 : initialHeadword;
        entry.phonetic = ask("Phonetic hint (optional, Enter to skip): ", true);

        do {
            Sense sense;
            sense.partOfSpeech = ask("Part of speech (e.g. n., v., adj.): ", true);
            sense.chinese = ask("Chinese meaning: ");
            sense.example = ask("Example sentence (Enter to skip): ", true);
            entry.senses.push_back(move(sense));
            if (entry.senses.size() >= 20) {
                break;
            }
        } while (ask("Add another sense? (y/N): ", true) == "y");

        return entry;
    }

    void addEntryFlow() {
        Entry entry = promptEntry();
        if (!service_.addEntry(entry)) {
            cout << "The headword already exists; use Update (2) instead.\n";
            return;
        }
        cout << "Added '" << entry.headword << "'.\n";
    }

    void updateEntryFlow() {
        const string headword = ask("Headword to update: ");
        const auto existing = service_.peekEntry(headword);
        if (!existing) {
            cout << "Not found: " << headword << "\n";
            return;
        }
        cout << "Current record (all senses will be replaced):\n";
        printEntry(*existing);
        Entry replacement = promptEntry(existing->headword);
        if (!service_.updateEntry(replacement)) {
            cout << "Update failed: the entry no longer exists.\n";
            return;
        }
        cout << "Updated '" << replacement.headword << "'.\n";
    }

    void deleteEntryFlow() {
        const string headword = ask("Headword to delete: ");
        if (!service_.removeEntry(headword)) {
            cout << "Not found: " << headword << "\n";
            return;
        }
        cout << "Deleted '" << headword << "'. Undo is available (9).\n";
    }

    // ---- searching ------------------------------------------------------
    void searchEnglishFlow() {
        const string word = ask("English word: ");
        const auto entry = service_.lookup(word);
        if (!entry) {
            cout << "Not found: " << word << "\n";
            const auto suggestions = service_.fuzzySearch(word, 2, 5);
            if (!suggestions.empty()) {
                cout << "Did you mean:";
                for (const string& item : suggestions) {
                    cout << " " << item;
                }
                cout << " ?\n";
            }
            return;
        }
        printEntry(*entry);
    }

    void searchChineseFlow() {
        const string chinese = ask("Chinese word or phrase: ");
        const auto words = service_.reverseLookup(chinese, 20);
        if (words.empty()) {
            cout << "No English entry carries that Chinese meaning.\n";
            return;
        }
        cout << "Matches for '" << chinese << "':\n";
        for (const string& word : words) {
            const auto entry = service_.peekEntry(word);
            if (entry) {
                printEntry(*entry, true);
            } else {
                cout << "  " << word << "\n";
            }
        }
    }

    void suggestFlow() {
        const string prefix = ask("Prefix: ");
        const auto words = service_.suggest(prefix, readCount("Max results [10]: ", 10));
        if (words.empty()) {
            cout << "No indexed word starts with '" << prefix << "'.\n";
            return;
        }
        cout << "Autocomplete:\n";
        for (const string& word : words) {
            cout << "  " << word << "\n";
        }
    }

    void prefixFlow() {
        const string prefix = ask("Prefix: ");
        const size_t limit = readCount("Max results [10]: ", 10);
        const auto entries = service_.prefixEntries(prefix, limit);
        if (entries.empty()) {
            cout << "The " << service_.backendName() << " back end returned no match.\n";
            return;
        }
        for (const Entry& entry : entries) {
            cout << "  " << entry.headword << "  -  " << entry.primaryChinese() << "\n";
        }
    }

    void fuzzyFlow() {
        const string word = ask("Word (possibly misspelled): ");
        const size_t distance = readCount("Max edit distance [2]: ", 2);
        const auto matches = service_.fuzzySearch(word, distance, 10);
        if (matches.empty()) {
            cout << "No word within edit distance " << distance << ".\n";
            return;
        }
        cout << "Closest matches:\n";
        for (const string& match : matches) {
            cout << "  " << match << "\n";
        }
    }

    // ---- undo / history -------------------------------------------------
    void undoFlow() {
        if (!service_.undo()) {
            cout << "Nothing to undo.\n";
            return;
        }
        cout << "Undone. Undo depth: " << service_.undoDepth() << "\n";
    }

    void redoFlow() {
        if (!service_.redo()) {
            cout << "Nothing to redo.\n";
            return;
        }
        cout << "Redone.\n";
    }

    void historyFlow() {
        const auto recent = service_.recentSearches(15);
        if (recent.empty()) {
            cout << "No searches recorded yet.\n";
            return;
        }
        cout << "Recent searches (newest first):\n";
        for (size_t i = 0; i < recent.size(); ++i) {
            cout << "  " << (i + 1) << ". " << recent[i] << "\n";
        }
    }

    void backFlow() {
        const auto previous = service_.previousSearch();
        if (!previous) {
            cout << "Search history is empty.\n";
            return;
        }
        const auto entry = service_.lookup(*previous);
        cout << "Previous search: " << *previous << "\n";
        if (entry) {
            printEntry(*entry);
        }
    }

    // ---- statistics / listing ------------------------------------------
    void statisticsFlow() {
        const CacheStats stats = service_.cacheStats();
        cout << "Entries: " << service_.size() << ", senses: " << service_.senseCount()
                  << "\nBack end: " << service_.backendName()
                  << "\nCache: " << service_.cacheSize() << "/" << service_.cacheCapacity()
                  << " entries, "
                  << stats.hits << " hits, " << stats.misses << " misses ("
                  << fixed << setprecision(1) << (stats.hitRate() * 100.0) << "%)\n"
                  << "Undo depth: " << service_.undoDepth()
                  << ", redo available: " << (service_.canRedo() ? "yes" : "no") << "\n";

        const auto top = service_.topSearched(5);
        if (top.empty()) {
            cout << "No search statistics yet.\n";
            return;
        }
        cout << "Top searched:\n";
        for (const auto& item : top) {
            cout << "  " << item.first << " : " << item.second << "\n";
        }
    }

    void listFlow() {
        const size_t limit = readCount("How many headwords to list [20]: ", 20);
        const auto entries = service_.snapshot();
        const size_t count = limit == 0 ? entries.size() : min(limit, entries.size());
        for (size_t i = 0; i < count; ++i) {
            cout << "  " << (i + 1) << ". " << entries[i].headword << "  -  "
                      << entries[i].primaryChinese() << "\n";
        }
        cout << "Showing " << count << " of " << entries.size() << " entries.\n";
    }

    // ---- back end / benchmark ------------------------------------------
    void switchBackendFlow() {
        cout << "Current back end: " << service_.backendName() << "\n"
                  << "Choose: hash (hash table) or bst (binary search tree): ";
        const string chosen = readLine("");
        service_.switchBackend(makeBackend(chosen));
        cout << "Switched to " << service_.backendName() << "; "
                  << service_.size() << " entries re-indexed.\n";
    }

    void benchmarkFlow() {
        const vector<Entry> sample = service_.snapshot();
        if (sample.empty()) {
            cout << "The dictionary is empty; nothing to benchmark.\n";
            return;
        }
        cout << "Running benchmark on " << sample.size() << " entries...\n";
        const BenchmarkResult result = dictionary::runBenchmark(sample);

        cout << fixed << setprecision(3)
                  << "Build:      hash " << result.hashBuildMs << " ms | bst "
                  << result.bstBuildMs << " ms (bst height " << result.bstHeight << ")\n"
                  << "Lookup x" << result.lookupIterations << ": hash " << result.hashLookupMs
                  << " ms | bst " << result.bstLookupMs << " ms\n"
                  << "Prefix x" << result.prefixIterations << ": hash " << result.hashPrefixMs
                  << " ms | bst " << result.bstPrefixMs << " ms ("
                  << result.hashPrefixMatches << "/" << result.bstPrefixMatches << " matches)\n";
    }

    // ---- persistence ----------------------------------------------------
    void saveFlow() {
        service_.saveToFile(savePath_);
        service_.saveCounts(countsSavePath_);
        cout << "Saved to " << savePath_ << " (and " << countsSavePath_ << ").\n";
    }

    void loadFlow() {
        const string path = ask("Path to CSV file: ");
        service_.loadFromFile(path);
        cout << "Loaded " << service_.size() << " entries from " << path << ".\n";
    }

    string dataDirectory_;
    string dictionaryPath_;
    string countsPath_;
    string savePath_ = "";
    string countsSavePath_ = "";
    DictionaryService service_;
};

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

using namespace std;
    string dataDirectory = "data";
    string backendName = "hash";
    for (int i = 1; i < argc; ++i) {
        const string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            cout << "Usage: dictionary [--data <dir>] [--backend hash|bst]\n"
                      << "  --data      directory for dictionary.csv and stats.csv (default: data)\n"
                      << "  --backend   initial storage strategy (default: hash)\n";
            return 0;
        }
        if (argument == "--data" && i + 1 < argc) {
            dataDirectory = argv[++i];
        } else if (argument == "--backend" && i + 1 < argc) {
            backendName = argv[++i];
        } else {
            cerr << "Unknown argument: " << argument << " (try --help)\n";
            return 1;
        }
    }

    ConsoleApp app(dataDirectory, backendName);
    return app.run();
}
