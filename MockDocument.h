#pragma once
#include "IDocument.h"
#include <algorithm>

class MockDocument : public IDocument {
    std::vector<std::string> lines = {"int main() {", "    return 0;", "}"};
    int r = 0, c = 0;
public:
    bool loadFromFile(const std::string&) override { return true; }
    bool saveToFile(const std::string&) override { return true; }
    bool isModified() const override { return false; }

    void insertChar(char ch) override { lines[r].insert(lines[r].begin() + c, ch); c++; }
    void deleteChar() override { if (c > 0) { lines[r].erase(lines[r].begin() + c - 1); c--; } }
    void insertNewline() override { lines.insert(lines.begin() + r + 1, ""); r++; c = 0; }
    void replaceText(int row, int col, int len, const std::string& rep) override {
        lines[row].replace(col, len, rep);
    }

    void undo() override {}
    void redo() override {}

    void moveCursor(int dr, int dc) override {
        r = std::max(0, std::min((int)lines.size() - 1, r + dr));
        c = std::max(0, std::min((int)lines[r].size(), c + dc));
    }
    void setCursor(int row, int col) override { r = row; c = col; }
    int getCursorRow() const override { return r; }
    int getCursorCol() const override { return c; }
    int getLineCount() const override { return (int)lines.size(); }
    std::string getLineText(int row) const override { return lines[row]; }
    std::vector<std::string> getAllLines() const override { return lines; }
};