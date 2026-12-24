// BstDictionary.hpp
// Storage strategy #2: a hand-written binary search tree (BST).
//
// Why write our own tree instead of using std::map?
//   std::map is normally a red-black tree; the course asks us to demonstrate
//   the data structure itself.  This implementation owns its nodes with
//   std::unique_ptr, implements the classic three erase cases and exposes
//   height() so the report can show the O(n) degeneration risk (an open issue
//   that is analysed in docs/DESIGN.md and partially mitigated by the
//   DictionaryService's benchmark and backend switch).
//
// Complexity (h = height, n = number of entries):
//   insert / find / erase : O(h)  -> O(log n) balanced, O(n) degenerate
//   prefix                 : O(log n + m)  where m = number of matches
//   keys                   : O(n) inorder traversal, already sorted
//
// The ordered traversal is the reason this back end exists: prefix queries and
// "list all words" are much cheaper than in the hash table.

#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "dictionary/IDictionary.hpp"

namespace dictionary {

class BstDictionary : public IDictionary {
public:
    BstDictionary() = default;
    ~BstDictionary() override = default;

    // Nodes are uniquely owned; copying a tree would be expensive and is not
    // needed by any caller, so the copy operations are deleted (Rule of Five).
    BstDictionary(const BstDictionary&) = delete;
    BstDictionary& operator=(const BstDictionary&) = delete;
    BstDictionary(BstDictionary&&) noexcept = default;
    BstDictionary& operator=(BstDictionary&&) noexcept = default;

    bool insert(const Entry& entry) override;
    bool update(const Entry& entry) override;
    bool erase(const std::string& headword) override;
    std::optional<Entry> find(const std::string& headword) const override;
    bool contains(const std::string& headword) const override;
    std::size_t size() const noexcept override;
    void clear() noexcept override;
    std::vector<std::string> keys() const override;
    std::vector<Entry> prefix(const std::string& prefix, std::size_t limit) const override;
    std::string backendName() const override { return "BinarySearchTree"; }

    /// Height of the tree (0 for an empty tree, 1 for a single node).
    /// Exposed for diagnostics: a height close to size() means degeneration.
    std::size_t height() const noexcept;

private:
    struct Node {
        std::string key;
        Entry value;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        Node(std::string k, const Entry& v) : key(std::move(k)), value(v) {}
    };

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;

    static Node* findNode(Node* node, const std::string& key);
    static const Node* findNode(const Node* node, const std::string& key);
    static std::size_t heightOf(const Node* node);
    static void collectKeys(const Node* node, std::vector<std::string>& out);
};

}  // namespace dictionary
