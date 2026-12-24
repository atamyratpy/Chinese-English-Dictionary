// UndoManager.hpp
// Data structure #5: two stacks implementing undo / redo (Command pattern).
//
// Scenario solved:
//   Editing a dictionary is destructive; a mistyped delete must be recoverable.
//   Each successful mutation is recorded as a value object holding everything
//   needed to invert it, so the store itself does not need a transaction API.
//
// Semantics:
//   record()  pushes onto the undo stack and clears the redo stack (the
//             classic editor rule: a new edit invalidates the redo branch).
//   undo()    pops undo -> caller applies the inverse -> pushed onto redo.
//   redo()    pops redo -> caller re-applies -> pushed back onto undo.
//   Both operations are O(1); memory is O(number of live edits), and the CLI
//   deliberately keeps the history unbounded to demonstrate the risk noted in
//   docs/DESIGN.md.

#pragma once

#include <stack>

#include "dictionary/Types.hpp"

namespace dictionary {

enum class EditKind {
    Add,     ///< payload was inserted; inverse = erase payload.headword
    Remove,  ///< payload was deleted; inverse = insert payload
    Update   ///< previous was replaced by payload; inverse = update(previous)
};

struct EditRecord {
    EditKind kind = EditKind::Add;
    Entry payload;   ///< Added entry / removed entry / new version.
    Entry previous;  ///< Only meaningful for EditKind::Update.
};

class UndoManager {
public:
    void record(EditRecord record) {
        undo_.push(std::move(record));
        while (!redo_.empty()) {
            redo_.pop();  // new edit invalidates the redo branch
        }
    }

    bool undo(EditRecord& out) {
        if (undo_.empty()) {
            return false;
        }
        out = std::move(undo_.top());
        undo_.pop();
        redo_.push(out);  // keep a copy for redo
        return true;
    }

    bool redo(EditRecord& out) {
        if (redo_.empty()) {
            return false;
        }
        out = std::move(redo_.top());
        redo_.pop();
        undo_.push(out);
        return true;
    }

    bool canUndo() const noexcept { return !undo_.empty(); }
    bool canRedo() const noexcept { return !redo_.empty(); }
    std::size_t undoDepth() const noexcept { return undo_.size(); }
    std::size_t redoDepth() const noexcept { return redo_.size(); }

    void clear() {
        while (!undo_.empty()) undo_.pop();
        while (!redo_.empty()) redo_.pop();
    }

private:
    std::stack<EditRecord> undo_;
    std::stack<EditRecord> redo_;
};

}  // namespace dictionary
