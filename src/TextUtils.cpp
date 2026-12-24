// TextUtils.cpp
// Implementation of the text helpers declared in TextUtils.hpp.

#include "dictionary/TextUtils.hpp"

#include <algorithm>
#include <cctype>
#include <vector>

using namespace std;

namespace dictionary::text {
namespace {

/// ASCII whitespace only; isspace would depend on the current locale.
bool isAsciiSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
}

/// Splits a UTF-8 string into code points represented as short byte strings.
/// Malformed sequences are treated as single bytes so the function never fails.
vector<string> splitUtf8(const string& value) {
    vector<string> codePoints;
    size_t index = 0;
    while (index < value.size()) {
        unsigned char lead = static_cast<unsigned char>(value[index]);
        size_t length = 1;
        if ((lead & 0xE0) == 0xC0) {
            length = 2;
        } else if ((lead & 0xF0) == 0xE0) {
            length = 3;
        } else if ((lead & 0xF8) == 0xF0) {
            length = 4;
        }
        if (index + length > value.size()) {
            length = 1;  // truncated sequence: consume one byte
        }
        codePoints.push_back(value.substr(index, length));
        index += length;
    }
    return codePoints;
}

}  // namespace

string trim(const string& value) {
    size_t begin = 0;
    size_t end = value.size();
    while (begin < end && isAsciiSpace(value[begin])) {
        ++begin;
    }
    while (end > begin && isAsciiSpace(value[end - 1])) {
        --end;
    }
    return value.substr(begin, end - begin);
}

string toLowerAscii(const string& value) {
    string result = value;
    for (char& ch : result) {
        unsigned char byte = static_cast<unsigned char>(ch);
        if (byte >= 'A' && byte <= 'Z') {
            ch = static_cast<char>(byte - 'A' + 'a');
        }
    }
    return result;
}

string normalizeHeadword(const string& value) {
    string lower = toLowerAscii(trim(value));
    string result;
    result.reserve(lower.size());
    bool pendingSpace = false;
    for (char ch : lower) {
        if (isAsciiSpace(ch)) {
            pendingSpace = !result.empty();  // no leading space
            continue;
        }
        if (pendingSpace) {
            result.push_back(' ');
            pendingSpace = false;
        }
        result.push_back(ch);
    }
    return result;  // a trailing pendingSpace is intentionally dropped
}

string normalizeChinese(const string& value) {
    string result;
    result.reserve(value.size());
    for (char ch : trim(value)) {
        if (ch != ' ') {
            result.push_back(ch);
        }
    }
    return result;
}

bool startsWith(const string& value, const string& prefix) {
    return value.size() >= prefix.size() &&
           value.compare(0, prefix.size(), prefix) == 0;
}

size_t utf8Length(const string& value) {
    return splitUtf8(value).size();
}

size_t levenshtein(const string& lhs, const string& rhs) {
    const vector<string> a = splitUtf8(lhs);
    const vector<string> b = splitUtf8(rhs);
    if (a.empty()) {
        return b.size();
    }
    if (b.empty()) {
        return a.size();
    }

    // Classic dynamic programming with two rolling rows: O(a * b) time,
    // O(b) memory.
    vector<size_t> previous(b.size() + 1);
    vector<size_t> current(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) {
        previous[j] = j;
    }
    for (size_t i = 1; i <= a.size(); ++i) {
        current[0] = i;
        for (size_t j = 1; j <= b.size(); ++j) {
            const size_t substitution =
                previous[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            const size_t insertion = current[j - 1] + 1;
            const size_t deletion = previous[j] + 1;
            current[j] = min({substitution, insertion, deletion});
        }
        previous.swap(current);
    }
    return previous[b.size()];
}

}  // namespace dictionary::text
