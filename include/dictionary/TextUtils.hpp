// TextUtils.hpp
// Small, dependency-free text helpers.
//
// Scope decision:
//   The project deliberately avoids ICU / locale-dependent case folding.  Only
//   ASCII is lowercased, because English headwords are ASCII while Chinese
//   characters, spaces and punctuation must be preserved byte-for-byte.  This
//   keeps the behaviour reproducible on every platform and is documented as an
//   open issue in docs/DESIGN.md (full Unicode case folding is future work).

#pragma once

#include <cstddef>
#include <string>

namespace dictionary::text {

/// Removes leading and trailing ASCII whitespace.
std::string trim(const std::string& value);

/// Lowercases only the ASCII letters A-Z; every other byte is untouched.
std::string toLowerAscii(const std::string& value);

/// Canonical form for English keys: trimmed, ASCII-lowercased, inner runs of
/// whitespace collapsed to one space.  Example: "  Abandon " -> "abandon".
std::string normalizeHeadword(const std::string& value);

/// Canonical form for Chinese lookup keys: trimmed and all ASCII spaces removed
/// so "放 弃" and "放弃" address the same reverse-index bucket.
std::string normalizeChinese(const std::string& value);

/// True when `value` begins with `prefix` (byte-wise, UTF-8 safe for prefixes
/// that end on a character boundary).
bool startsWith(const std::string& value, const std::string& prefix);

/// Number of Unicode code points (UTF-8 aware), not bytes.
std::size_t utf8Length(const std::string& value);

/// Levenshtein edit distance measured in Unicode code points.
/// Used by DictionaryService::fuzzySearch for typo tolerance.
std::size_t levenshtein(const std::string& lhs, const std::string& rhs);

}  // namespace dictionary::text
