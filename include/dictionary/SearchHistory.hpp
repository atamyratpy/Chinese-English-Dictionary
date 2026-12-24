// SearchHistory.hpp
// Data structure #4: a bounded LIFO history of the words the user searched.
//
// Scenario solved:
//   "Go back to the previous word" is a natural navigation feature in a
//   dictionary application.  A stack (LIFO) is the textbook structure for it.
//   std::stack cannot drop its oldest element, so the container adapter is
//   replaced by std::deque used with strict stack discipline (push_back /
//   pop_back); capacity trimming from the front is the only extension.
//
// Consecutive duplicates are skipped so pressing "back" never returns the same
// word twice in a row.

#pragma once

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace dictionary {

class SearchHistory {
public:
    explicit SearchHistory(std::size_t capacity = 20) : capacity_(capacity) {}

    /// Records a new search (LIFO push).  Ignores an immediate repeat.
    void push(const std::string& headword) {
        if (headword.empty() || (!stack_.empty() && stack_.back() == headword)) {
            return;
        }
        stack_.push_back(headword);
        while (stack_.size() > capacity_) {
            stack_.pop_front();  // forget the oldest search first
        }
    }

    /// Pops the most recent word ("back" navigation); false when empty.
    bool pop(std::string& out) {
        if (stack_.empty()) {
            return false;
        }
        out = std::move(stack_.back());
        stack_.pop_back();
        return true;
    }

    /// Most recent word without removing it.
    std::optional<std::string> top() const {
        if (stack_.empty()) {
            return std::nullopt;
        }
        return stack_.back();
    }

    /// Newest-first snapshot for display purposes.
    std::vector<std::string> recent(std::size_t limit) const {
        std::vector<std::string> result;
        for (auto it = stack_.rbegin(); it != stack_.rend() && result.size() < limit; ++it) {
            result.push_back(*it);
        }
        return result;
    }

    std::size_t size() const noexcept { return stack_.size(); }
    std::size_t capacity() const noexcept { return capacity_; }
    void clear() noexcept { stack_.clear(); }

private:
    std::deque<std::string> stack_;
    std::size_t capacity_;
};

}  // namespace dictionary
