// BstDictionary.cpp
// Hand-written binary search tree implementation.

#include "dictionary/BstDictionary.hpp"

#include <algorithm>

#include "dictionary/TextUtils.hpp"

using namespace std;

namespace dictionary {

BstDictionary::Node* BstDictionary::findNode(Node* node, const string& key) {
    while (node != nullptr) {
        if (key < node->key) {
            node = node->left.get();
        } else if (node->key < key) {
            node = node->right.get();
        } else {
            return node;
        }
    }
    return nullptr;
}

const BstDictionary::Node* BstDictionary::findNode(const Node* node, const string& key) {
    while (node != nullptr) {
        if (key < node->key) {
            node = node->left.get();
        } else if (node->key < key) {
            node = node->right.get();
        } else {
            return node;
        }
    }
    return nullptr;
}

size_t BstDictionary::heightOf(const Node* node) {
    if (node == nullptr) {
        return 0;
    }
    // The tree height is bounded by the key count, so recursion depth is safe
    // for the data sizes this project targets.
    return 1 + max(heightOf(node->left.get()), heightOf(node->right.get()));
}

void BstDictionary::collectKeys(const Node* node, vector<string>& out) {
    if (node == nullptr) {
        return;
    }
    collectKeys(node->left.get(), out);
    out.push_back(node->key);
    collectKeys(node->right.get(), out);
}

bool BstDictionary::insert(const Entry& entry) {
    unique_ptr<Node>* link = &root_;
    while (*link != nullptr) {
        if (entry.headword < (*link)->key) {
            link = &(*link)->left;
        } else if ((*link)->key < entry.headword) {
            link = &(*link)->right;
        } else {
            return false;  // duplicate key: insertion is a no-op
        }
    }
    *link = make_unique<Node>(entry.headword, entry);
    ++size_;
    return true;
}

bool BstDictionary::update(const Entry& entry) {
    Node* node = findNode(root_.get(), entry.headword);
    if (node == nullptr) {
        return false;
    }
    node->value = entry;
    return true;
}

bool BstDictionary::erase(const string& headword) {
    // Locate the owning slot so the node can be unlinked without copying keys.
    unique_ptr<Node>* link = &root_;
    while (*link != nullptr) {
        if (headword < (*link)->key) {
            link = &(*link)->left;
        } else if ((*link)->key < headword) {
            link = &(*link)->right;
        } else {
            break;
        }
    }
    if (*link == nullptr) {
        return false;
    }

    Node* target = link->get();
    if (target->left != nullptr && target->right != nullptr) {
        // Case 3: two children.  Replace the payload with the in-order successor
        // (minimum of the right subtree), then unlink that successor, which by
        // definition has no left child.
        unique_ptr<Node>* successorLink = &target->right;
        while ((*successorLink)->left != nullptr) {
            successorLink = &(*successorLink)->left;
        }
        Node* successor = successorLink->get();
        target->key = successor->key;
        target->value = successor->value;

        unique_ptr<Node> orphan = move(*successorLink);
        *successorLink = move(orphan->right);  // successor has no left child
    } else {
        // Case 1 and 2: at most one child; splice it into the parent slot.
        unique_ptr<Node> orphan = move(*link);
        *link = orphan->left != nullptr ? move(orphan->left) : move(orphan->right);
    }
    --size_;
    return true;
}

optional<Entry> BstDictionary::find(const string& headword) const {
    const Node* node = findNode(root_.get(), headword);
    if (node == nullptr) {
        return nullopt;
    }
    return node->value;
}

bool BstDictionary::contains(const string& headword) const {
    return findNode(root_.get(), headword) != nullptr;
}

size_t BstDictionary::size() const noexcept {
    return size_;
}

size_t BstDictionary::height() const noexcept {
    return heightOf(root_.get());
}

void BstDictionary::clear() noexcept {
    root_.reset();
    size_ = 0;
}

vector<string> BstDictionary::keys() const {
    vector<string> result;
    result.reserve(size_);
    collectKeys(root_.get(), result);  // inorder => sorted for free
    return result;
}

vector<Entry> BstDictionary::prefix(const string& prefix, size_t limit) const {
    vector<Entry> result;
    if (limit == 0) {
        return result;
    }

    // Build the search path to the lower bound.  The stack holds exactly the
    // nodes whose left subtrees are still pending, with the lower bound on top.
    // Descending into the lower bound's left subtree would be wrong: every key
    // there is smaller than the prefix.
    vector<const Node*> stack;
    const Node* current = root_.get();
    while (current != nullptr) {
        if (!(current->key < prefix)) {  // current->key >= prefix
            stack.push_back(current);
            current = current->left.get();
        } else {
            current = current->right.get();
        }
    }

    while (!stack.empty()) {
        const Node* node = stack.back();
        stack.pop_back();

        if (!text::startsWith(node->key, prefix)) {
            break;  // sorted order => the contiguous prefix range has ended
        }
        result.push_back(node->value);
        if (result.size() == limit) {
            break;
        }

        // In-order continuation: push the left spine of the right subtree.
        const Node* next = node->right.get();
        while (next != nullptr) {
            stack.push_back(next);
            next = next->left.get();
        }
    }
    return result;
}

}  // namespace dictionary
