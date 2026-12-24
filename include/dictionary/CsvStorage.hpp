// CsvStorage.hpp
// File persistence layer (RFC 4180-style quoting, atomic replace).
//
// Open issues addressed here:
//   1. Delimiter collisions: Chinese examples often contain commas and quotes,
//      so fields are quoted and embedded quotes are doubled.  Newlines inside
//      fields are replaced by spaces on save (the format is line oriented).
//   2. Partial writes: saving first writes "<path>.tmp", then renames it over
//      the target.  A crash therefore leaves either the old or the new file,
//      never a half-written dictionary.
//   3. Bad input: every malformed row is rejected with a message that carries
//      the file name and line number, instead of silently skipping data.
//   4. Multiple senses per headword: the file is flat (one row per sense);
//      load() merges consecutive/duplicate headword rows into one Entry.
//
// File layout (one row per sense):
//   headword,phonetic,partOfSpeech,chinese,example
// Lines starting with '#' and blank lines are ignored, which keeps the file
// self-documenting and lets users add comments.

#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "dictionary/Types.hpp"

namespace dictionary {

class CsvStorage {
public:
    /// Reads a dictionary file.  Rows with the same headword are merged.
    /// Throws StorageError on I/O failure or malformed data.
    static std::vector<Entry> load(const std::string& path);

    /// Writes all entries atomically.  Throws StorageError on failure.
    static void save(const std::vector<Entry>& entries, const std::string& path);

    /// Loads the search-frequency side file (headword,count).
    static std::unordered_map<std::string, std::size_t> loadCounts(const std::string& path);

    /// Atomically writes the search-frequency side file.
    static void saveCounts(const std::unordered_map<std::string, std::size_t>& counts,
                           const std::string& path);

private:
    static std::string escapeField(const std::string& value);
    static std::vector<std::string> parseRow(const std::string& line);
    static void replaceAtomically(const std::string& temporaryPath, const std::string& targetPath);
};

}  // namespace dictionary
