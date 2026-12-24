// Types.hpp
// Core value types shared by every dictionary back end.
//
// Design note:
//   A dictionary record is *not* a single string translation.  A headword can
//   carry several senses (part of speech + Chinese meaning + example), which is
//   the minimum a real bilingual dictionary needs.  Keeping the record as a
//   value type makes it copyable, cacheable and serialisable without ownership
//   problems.

#pragma once

#include <stdexcept>
#include <string>
#include <vector>

namespace dictionary {

/// One translation of a headword.
struct Sense {
    std::string partOfSpeech;  ///< e.g. "n.", "v.", "adj."
    std::string chinese;       ///< Chinese meaning, e.g. "放弃"
    std::string example;       ///< Example sentence, may be empty.

    bool empty() const noexcept {
        return partOfSpeech.empty() && chinese.empty() && example.empty();
    }
};

/// A dictionary record keyed by its English headword.
struct Entry {
    std::string headword;         ///< English headword, stored in normalised form.
    std::string phonetic;         ///< Optional pronunciation hint, e.g. "/əˈbændən/".
    std::vector<Sense> senses;    ///< At least one sense for a valid entry.

    bool isValid() const noexcept {
        return !headword.empty() && !senses.empty();
    }

    /// First Chinese meaning, used for compact listings and the reverse index.
    const std::string& primaryChinese() const {
        static const std::string kEmpty;
        return senses.empty() ? kEmpty : senses.front().chinese;
    }
};

/// Base class for all recoverable domain errors.
class DictionaryError : public std::runtime_error {
public:
    explicit DictionaryError(const std::string& message) : std::runtime_error(message) {}
};

/// Raised when a file cannot be read, parsed or written.
class StorageError : public DictionaryError {
public:
    explicit StorageError(const std::string& message) : DictionaryError(message) {}
};

/// Raised when caller-supplied data violates the domain contract.
class ValidationError : public DictionaryError {
public:
    explicit ValidationError(const std::string& message) : DictionaryError(message) {}
};

}  // namespace dictionary
