// TrieIndex.cpp
// Prefix-tree (trie) implementation.

#include "dictionary/TrieIndex.hpp"

#include <algorithm>

using namespace std;

namespace dictionary {

TrieIndex::TrieIndex() : root_(make_unique<Node>()) {}

bool TrieIndex::insert(const string& word) {
    Node* node = root_.get();
    for (char ch : word) {
        auto& slot = node->children[ch];
        if (!slot) {
            slot = make_unique<Node>();
        }
        node = slot.get();
    }
    if (node->terminal) {
        return false;  // word already indexed
    }
    node->terminal = true;
    ++size_;
    return true;
}

TrieIndex::Node* TrieIndex::findNode(const string& word) {
    Node* node = root_.get();
    for (char ch : word) {
        auto it = node->children.find(ch);
        if (it == node->children.end()) {
            return nullptr;
        }
        node = it->second.get();
    }
    return node;
}

const TrieIndex::Node* TrieIndex::findNode(const string& word) const {
    const Node* node = root_.get();
    for (char ch : word) {
        auto it = node->children.find(ch);
        if (it == node->children.end()) {
            return nullptr;
        }
        node = it->second.get();
    }
    return node;
}

bool TrieIndex::eraseWord(Node* node, const string& word, size_t depth, bool& removed) {
    if (depth == word.size()) {
        if (!node->terminal) {
            return false;
        }
        node->terminal = false;
        removed = true;
        return node->children.empty();  // safe to unlink this node from its parent
    }

    auto it = node->children.find(word[depth]);
    if (it == node->children.end()) {
        return false;
    }
    const bool childRemovable = eraseWord(it->second.get(), word, depth + 1, removed);
    if (childRemovable) {
        node->children.erase(it);
    }
    return removed && !node->terminal && node->children.empty();
}

bool TrieIndex::erase(const string& word) {
    bool removed = false;
    eraseWord(root_.get(), word, 0, removed);
    if (removed) {
        --size_;
    }
    return removed;
}

bool TrieIndex::contains(const string& word) const {
    const Node* node = findNode(word);
    return node != nullptr && node->terminal;
}

bool TrieIndex::collect(const Node* node, string& buffer,
                        vector<string>& out, size_t limit) {
    if (limit != 0 && out.size() >= limit) {
        return true;  // stop signal
    }
    if (node->terminal) {
        out.push_back(buffer);
        if (limit != 0 && out.size() >= limit) {
            return true;
        }
    }

    // Children are stored in an unordered_map; sort the edge labels so the
    // traversal is lexicographic.  UTF-8 byte order matches code point order.
    vector<char> labels;
    labels.reserve(node->children.size());
    for (const auto& pair : node->children) {
        labels.push_back(pair.first);
    }
    sort(labels.begin(), labels.end());

    for (char label : labels) {
        auto it = node->children.find(label);
        const size_t lengthBefore = buffer.size();
        buffer.push_back(label);
        if (collect(it->second.get(), buffer, out, limit)) {
            buffer.resize(lengthBefore);
            return true;
        }
        buffer.resize(lengthBefore);
    }
    return false;
}

vector<string> TrieIndex::complete(const string& prefix, size_t limit) const {
    vector<string> result;
    const Node* start = findNode(prefix);
    if (start == nullptr) {
        return result;
    }
    string buffer = prefix;
    collect(start, buffer, result, limit);
    return result;
}

void TrieIndex::clear() noexcept {
    root_ = make_unique<Node>();
    size_ = 0;
}

}  // namespace dictionary
