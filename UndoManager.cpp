#include "UndoManager.h"

void UndoManager::record(const EditCommand& cmd) {
    undoStack.push(cmd);
    while (!redoStack.empty()) {
        redoStack.pop();
    }
}

bool UndoManager::canUndo() const {
    return !undoStack.empty();
}

bool UndoManager::canRedo() const {
    return !redoStack.empty();
}

void UndoManager::clear() {
    while (!undoStack.empty()) {
        undoStack.pop();
    }
    while (!redoStack.empty()) {
        redoStack.pop();
    }
}

bool UndoManager::popUndo(EditCommand& out) {
    if (undoStack.empty()) {
        return false;
    }
    out = undoStack.top();
    undoStack.pop();
    redoStack.push(out);
    return true;
}

bool UndoManager::popRedo(EditCommand& out) {
    if (redoStack.empty()) {
        return false;
    }
    out = redoStack.top();
    redoStack.pop();
    undoStack.push(out);
    return true;
}
