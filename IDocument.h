#pragma once
#include <string>
#include <vector>

class IDocument {
public:
    virtual ~IDocument() = default;

    // File operations
    virtual bool loadFromFile(const std::string& filename) = 0;
    virtual bool saveToFile(const std::string& filename) = 0;
    virtual bool isModified() const = 0;

    // Editing
    virtual void insertChar(char c) = 0;
    virtual void deleteChar() = 0;             // Backspace
    virtual void insertNewline() = 0;          // Enter
    virtual void replaceText(int row, int col, int length, const std::string& replacement) = 0;

    // Undo / Redo
    virtual void undo() = 0;
    virtual void redo() = 0;

    // Cursor (0-indexed)
    virtual void moveCursor(int dRow, int dCol) = 0;
    virtual void setCursor(int row, int col) = 0;
    virtual int getCursorRow() const = 0;
    virtual int getCursorCol() const = 0;

    // Read-only access for Renderer & SearchEngine
    virtual int getLineCount() const = 0;
    virtual std::string getLineText(int row) const = 0;
    virtual std::vector<std::string> getAllLines() const = 0;
};