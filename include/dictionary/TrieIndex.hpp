// TrieIndex.hpp
// Data structure #3: a trie used as an autocomplete / prefix index.
//
// Why a trie on top of the dictionary store?
//   Hash table and BST both need O(log n) or O(n) work to answer "which words
//   start with 'ab'?".  A trie walks only the prefix and then the matching
//   subtree: O(k) to locate the prefix node plus O(m) to emit m results.  This
//   is the classic autocomplete structure and shows a *different* scenario for
//   the same key set, as the assignment allows.
//
// Implementation details:
//   * Edge labels are UTF-8 bytes (char).  Chinese headwords therefore work
//     without decoding: a prefix that ends on a character boundary maps to a
//     unique node path.
//   * Nodes own children through std::unique_ptr, so erase()/clear() are RAII
//     safe and no manual delete is required.
//   * complete() is depth-first in lexicographic order, capped by `limit`.

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace dictionary {

class TrieIndex {
public:
    TrieIndex();

    // Non-copyable, movable: the trie owns a node tree.
    TrieIndex(const TrieIndex&) = delete;
    TrieIndex& operator=(const TrieIndex&) = delete;
    TrieIndex(TrieIndex&&) noexcept = default;
    TrieIndex& operator=(TrieIndex&&) noexcept = default;
    ~TrieIndex() = default;

    /// Adds a word.  Returns false when the word was already present.
    bool insert(const std::string& word);

    /// Removes a word.  Returns false when the word was absent.
    bool erase(const std::string& word);

    bool contains(const std::string& word) const;

    /// Autocomplete: all indexed words starting with `prefix`, lexicographic,
    /// at most `limit` results.  A limit of 0 means "no limit".
    std::vector<std::string> complete(const std::string& prefix, std::size_t limit = 0) const;

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    void clear() noexcept;

private:
    struct Node {
        std::unordered_map<char, std::unique_ptr<Node>> children;
        bool terminal = false;
    };

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

    const Node* findNode(const std::string& word) const;
    Node* findNode(const std::string& word);
    static bool eraseWord(Node* node, const std::string& word, std::size_t depth, bool& removed);
    static bool collect(const Node* node, std::string& buffer,
                        std::vector<std::string>& out, std::size_t limit);
};

}  // namespace dictionary
