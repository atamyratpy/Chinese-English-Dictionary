// CsvStorage.cpp
// CSV reading/writing with validation, merging and atomic replacement.

#include "dictionary/CsvStorage.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "dictionary/TextUtils.hpp"

using namespace std;

namespace dictionary {
namespace {

constexpr size_t kColumnCount = 5;

/// Strips a UTF-8 byte-order mark that some editors add to the first line.
void stripBom(string& line) {
    if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line.erase(0, 3);
    }
}

string sanitizeField(const string& value) {
    // The format is line oriented: a newline inside a field would split the row.
    string result;
    result.reserve(value.size());
    for (char ch : value) {
        result.push_back((ch == '\n' || ch == '\r') ? ' ' : ch);
    }
    return result;
}

}  // namespace

string CsvStorage::escapeField(const string& value) {
    const string sanitized = sanitizeField(value);
    const bool needsQuotes = sanitized.find(',') != string::npos ||
                             sanitized.find('"') != string::npos ||
                             (!sanitized.empty() && (sanitized.front() == ' ' || sanitized.back() == ' '));
    if (!needsQuotes) {
        return sanitized;
    }
    string quoted = "\"";
    for (char ch : sanitized) {
        if (ch == '"') {
            quoted += "\"\"";  // RFC 4180 escaping
        } else {
            quoted.push_back(ch);
        }
    }
    quoted.push_back('"');
    return quoted;
}

vector<string> CsvStorage::parseRow(const string& line) {
    vector<string> fields;
    string field;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field.push_back('"');  // escaped quote
                    ++i;
                } else {
                    inQuotes = false;  // closing quote
                }
            } else {
                field.push_back(ch);
            }
        } else if (ch == '"') {
            inQuotes = true;
        } else if (ch == ',') {
            fields.push_back(field);
            field.clear();
        } else {
            field.push_back(ch);
        }
    }
    if (inQuotes) {
        throw ValidationError("unterminated quoted field");
    }
    fields.push_back(field);
    return fields;
}

vector<Entry> CsvStorage::load(const string& path) {
    ifstream input(path, ios::binary);
    if (!input) {
        throw StorageError("cannot open dictionary file for reading: " + path);
    }

    vector<Entry> entries;
    unordered_map<string, size_t> indexByHeadword;
    string line;
    size_t lineNumber = 0;

    while (getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripBom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();  // tolerate CRLF files written on Windows
        }
        if (text::trim(line).empty() || line[0] == '#') {
            continue;
        }

        vector<string> fields;
        try {
            fields = parseRow(line);
        } catch (const ValidationError& error) {
            throw StorageError(path + ":" + to_string(lineNumber) + ": " + error.what());
        }
        if (fields.size() != kColumnCount) {
            throw StorageError(path + ":" + to_string(lineNumber) +
                               ": expected 5 columns, got " + to_string(fields.size()));
        }

        const string headword = text::normalizeHeadword(fields[0]);
        const string chinese = text::trim(fields[3]);
        if (headword.empty() || chinese.empty()) {
            throw StorageError(path + ":" + to_string(lineNumber) +
                               ": headword and Chinese meaning must not be empty");
        }

        Sense sense;
        sense.partOfSpeech = text::trim(fields[2]);
        sense.chinese = chinese;
        sense.example = text::trim(fields[4]);

        auto existing = indexByHeadword.find(headword);
        if (existing == indexByHeadword.end()) {
            Entry entry;
            entry.headword = headword;
            entry.phonetic = text::trim(fields[1]);
            entry.senses.push_back(move(sense));
            indexByHeadword.emplace(headword, entries.size());
            entries.push_back(move(entry));
        } else {
            entries[existing->second].senses.push_back(move(sense));
        }
    }

    if (input.bad()) {
        throw StorageError("I/O error while reading dictionary file: " + path);
    }
    return entries;
}

void CsvStorage::replaceAtomically(const string& temporaryPath,
                                   const string& targetPath) {
    error_code code;
    filesystem::rename(temporaryPath, targetPath, code);
    if (!code) {
        return;
    }
    // Windows cannot rename over an existing file; retry after removing it.
    filesystem::remove(targetPath, code);
    code.clear();
    filesystem::rename(temporaryPath, targetPath, code);
    if (code) {
        throw StorageError("cannot replace file " + targetPath + ": " + code.message());
    }
}

void CsvStorage::save(const vector<Entry>& entries, const string& path) {
    error_code code;
    const filesystem::path target(path);
    if (target.has_parent_path()) {
        filesystem::create_directories(target.parent_path(), code);
        if (code) {
            throw StorageError("cannot create directory for " + path + ": " + code.message());
        }
    }

    const string temporaryPath = path + ".tmp";
    ofstream output(temporaryPath, ios::binary | ios::trunc);
    if (!output) {
        throw StorageError("cannot open dictionary file for writing: " + temporaryPath);
    }

    output << "# Chinese-English dictionary data file\n"
           << "# Format: headword,phonetic,partOfSpeech,chinese,example "
              "(one row per sense)\n";

    for (const Entry& entry : entries) {
        for (const Sense& sense : entry.senses) {
            output << escapeField(entry.headword) << ',' << escapeField(entry.phonetic) << ','
                   << escapeField(sense.partOfSpeech) << ',' << escapeField(sense.chinese) << ','
                   << escapeField(sense.example) << '\n';
        }
    }
    output.flush();
    if (!output) {
        throw StorageError("write failure on " + temporaryPath);
    }
    output.close();

    replaceAtomically(temporaryPath, path);
}

unordered_map<string, size_t> CsvStorage::loadCounts(const string& path) {
    unordered_map<string, size_t> counts;
    ifstream input(path, ios::binary);
    if (!input) {
        return counts;  // the statistics file is optional
    }

    string line;
    size_t lineNumber = 0;
    while (getline(input, line)) {
        ++lineNumber;
        if (lineNumber == 1) {
            stripBom(line);
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (text::trim(line).empty() || line[0] == '#') {
            continue;
        }
        const vector<string> fields = parseRow(line);
        if (fields.size() != 2) {
            throw StorageError(path + ":" + to_string(lineNumber) +
                               ": expected 2 columns in statistics file");
        }
        try {
            const long long parsed = stoll(text::trim(fields[1]));
            if (parsed < 0) {
                throw invalid_argument("negative count");
            }
            counts[text::normalizeHeadword(fields[0])] = static_cast<size_t>(parsed);
        } catch (const exception&) {
            throw StorageError(path + ":" + to_string(lineNumber) +
                               ": count is not a non-negative integer");
        }
    }
    return counts;
}

void CsvStorage::saveCounts(const unordered_map<string, size_t>& counts,
                            const string& path) {
    error_code code;
    const filesystem::path target(path);
    if (target.has_parent_path()) {
        filesystem::create_directories(target.parent_path(), code);
        if (code) {
            throw StorageError("cannot create directory for " + path + ": " + code.message());
        }
    }

    const string temporaryPath = path + ".tmp";
    ofstream output(temporaryPath, ios::binary | ios::trunc);
    if (!output) {
        throw StorageError("cannot open statistics file for writing: " + temporaryPath);
    }
    output << "# headword,searchCount\n";
    for (const auto& pair : counts) {
        output << escapeField(pair.first) << ',' << pair.second << '\n';
    }
    output.flush();
    if (!output) {
        throw StorageError("write failure on " + temporaryPath);
    }
    output.close();
    replaceAtomically(temporaryPath, path);
}

}  // namespace dictionary
