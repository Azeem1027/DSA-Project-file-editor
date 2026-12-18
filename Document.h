#pragma once
#include "GapBuffer.h"
#include "IDocument.h"
#include "UndoManager.h"
#include <string>
#include <vector>

/**
 * @brief Doubly-linked-list line node holding a single line's GapBuffer.
 */
struct LineNode {
    GapBuffer buffer;
    LineNode* prev;
    LineNode* next;

    LineNode() : buffer(), prev(nullptr), next(nullptr) {}
    explicit LineNode(const std::string& text)
        : buffer(text), prev(nullptr), next(nullptr) {}
};

/**
 * @brief Core text document managing lines via a doubly linked list of GapBuffers
 *        and edit history via an UndoManager.
 *
 * Invariants:
 *   1. Always has at least 1 LineNode (lineCount >= 1).
 *   2. currLine always points to the node at cursorRow (0 <= cursorRow < lineCount).
 *   3. 0 <= cursorCol <= currLine->buffer.length().
 *   4. currLine->buffer.getCursorPos() == cursorCol.
 */
class Document : public IDocument {
private:
    LineNode* head;
    LineNode* tail;
    LineNode* currLine;
    int lineCount;
    int cursorRow;
    int cursorCol;
    bool modified;
    bool isApplyingUndoRedo;
    UndoManager undoManager;

    void freeAllLines();
    void initEmptyDocument();
    LineNode* getNodeAt(int row) const;
    void syncCursorBuffer();

public:
    Document();
    ~Document() override;

    // Non-copyable to prevent accidental shallow copies of linked nodes
    Document(const Document&) = delete;
    Document& operator=(const Document&) = delete;

    // File operations
    bool loadFromFile(const std::string& filename) override;
    bool saveToFile(const std::string& filename) override;
    bool isModified() const override;

    // Editing
    void insertChar(char c) override;
    void deleteChar() override;
    void insertNewline() override;
    void replaceText(int row, int col, int length, const std::string& replacement) override;

    // Undo / Redo
    void undo() override;
    void redo() override;

    // Cursor (0-indexed)
    void moveCursor(int dRow, int dCol) override;
    void setCursor(int row, int col) override;
    int getCursorRow() const override;
    int getCursorCol() const override;

    // Read-only access
    int getLineCount() const override;
    std::string getLineText(int row) const override;
    std::vector<std::string> getAllLines() const override;
};
