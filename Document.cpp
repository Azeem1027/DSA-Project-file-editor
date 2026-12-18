#include "Document.h"
#include <cstdlib>
#include <fstream>

namespace {
struct UndoGuard {
    bool& flag;
    explicit UndoGuard(bool& f) : flag(f) { flag = true; }
    ~UndoGuard() { flag = false; }
};
} // namespace

Document::Document()
    : head(nullptr),
      tail(nullptr),
      currLine(nullptr),
      lineCount(0),
      cursorRow(0),
      cursorCol(0),
      modified(false),
      isApplyingUndoRedo(false),
      undoManager() {
    initEmptyDocument();
}

Document::~Document() {
    freeAllLines();
}

void Document::freeAllLines() {
    LineNode* node = head;
    while (node != nullptr) {
        LineNode* nextNode = node->next;
        delete node;
        node = nextNode;
    }
    head = nullptr;
    tail = nullptr;
    currLine = nullptr;
    lineCount = 0;
}

void Document::initEmptyDocument() {
    freeAllLines();
    LineNode* emptyLine = new LineNode();
    head = emptyLine;
    tail = emptyLine;
    currLine = emptyLine;
    lineCount = 1;
    cursorRow = 0;
    cursorCol = 0;
}

LineNode* Document::getNodeAt(int row) const {
    if (row < 0 || row >= lineCount) {
        return nullptr;
    }
    if (row == cursorRow) {
        return currLine;
    }

    int distHead = row;
    int distTail = (lineCount - 1) - row;
    int distCurr = std::abs(row - cursorRow);

    if (distCurr <= distHead && distCurr <= distTail) {
        LineNode* node = currLine;
        int idx = cursorRow;
        while (idx < row) {
            node = node->next;
            ++idx;
        }
        while (idx > row) {
            node = node->prev;
            --idx;
        }
        return node;
    }

    if (distHead <= distTail) {
        LineNode* node = head;
        for (int i = 0; i < row; ++i) {
            node = node->next;
        }
        return node;
    }

    LineNode* node = tail;
    for (int i = lineCount - 1; i > row; --i) {
        node = node->prev;
    }
    return node;
}

void Document::syncCursorBuffer() {
    int len = currLine->buffer.length();
    if (cursorCol < 0) {
        cursorCol = 0;
    } else if (cursorCol > len) {
        cursorCol = len;
    }
    currLine->buffer.moveCursorTo(cursorCol);
}

bool Document::loadFromFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        initEmptyDocument();
        undoManager.clear();
        modified = false;
        return false;
    }

    freeAllLines();

    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        LineNode* node = new LineNode(line);
        if (head == nullptr) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
        ++lineCount;
    }

    if (head == nullptr) {
        initEmptyDocument();
    } else {
        currLine = head;
        cursorRow = 0;
        cursorCol = 0;
        currLine->buffer.moveCursorTo(0);
    }

    undoManager.clear();
    modified = false;
    return true;
}

bool Document::saveToFile(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    LineNode* node = head;
    while (node != nullptr) {
        file << node->buffer.getText();
        if (node->next != nullptr) {
            file << '\n';
        }
        node = node->next;
    }

    file.flush();
    if (file.fail()) {
        return false;
    }

    modified = false;
    return true;
}

bool Document::isModified() const {
    return modified;
}

void Document::insertChar(char c) {
    int insertCol = cursorCol;
    currLine->buffer.insertChar(c);
    ++cursorCol;
    modified = true;

    if (!isApplyingUndoRedo) {
        undoManager.record(EditCommand::makeInsertChar(cursorRow, insertCol, c));
    }
}

void Document::deleteChar() {
    if (cursorCol > 0) {
        char deleted = currLine->buffer.deleteChar();
        --cursorCol;
        modified = true;

        if (!isApplyingUndoRedo) {
            undoManager.record(EditCommand::makeDeleteChar(cursorRow, cursorCol, deleted));
        }
        return;
    }

    if (cursorRow > 0) {
        LineNode* upper = currLine->prev;
        LineNode* lower = currLine;
        int joinCol = upper->buffer.length();

        upper->buffer.append(lower->buffer.getText());

        upper->next = lower->next;
        if (lower->next != nullptr) {
            lower->next->prev = upper;
        } else {
            tail = upper;
        }
        delete lower;

        currLine = upper;
        --lineCount;
        --cursorRow;
        cursorCol = joinCol;
        currLine->buffer.moveCursorTo(cursorCol);
        modified = true;

        if (!isApplyingUndoRedo) {
            undoManager.record(EditCommand::makeMergeLines(cursorRow, joinCol));
        }
    }
}

void Document::insertNewline() {
    int splitRow = cursorRow;
    int splitCol = cursorCol;

    std::string rightHalf = currLine->buffer.splitRight();
    LineNode* newNode = new LineNode(rightHalf);

    newNode->prev = currLine;
    newNode->next = currLine->next;
    if (currLine->next != nullptr) {
        currLine->next->prev = newNode;
    } else {
        tail = newNode;
    }
    currLine->next = newNode;

    currLine = newNode;
    ++lineCount;
    ++cursorRow;
    cursorCol = 0;
    currLine->buffer.moveCursorTo(0);
    modified = true;

    if (!isApplyingUndoRedo) {
        undoManager.record(EditCommand::makeInsertNewline(splitRow, splitCol));
    }
}

void Document::replaceText(int row, int col, int length, const std::string& replacement) {
    LineNode* node = getNodeAt(row);
    if (node == nullptr) {
        return;
    }

    int lineLen = node->buffer.length();
    if (col < 0) {
        col = 0;
    } else if (col > lineLen) {
        col = lineLen;
    }

    if (length < 0) {
        length = 0;
    } else if (length > lineLen - col) {
        length = lineLen - col;
    }

    if (length == 0 && replacement.empty()) {
        return;
    }

    node->buffer.moveCursorTo(col + length);
    std::string oldText(static_cast<std::size_t>(length), '\0');
    for (int i = length - 1; i >= 0; --i) {
        oldText[static_cast<std::size_t>(i)] = node->buffer.deleteChar();
    }

    for (std::size_t i = 0; i < replacement.size(); ++i) {
        node->buffer.insertChar(replacement[i]);
    }

    if (row == cursorRow) {
        syncCursorBuffer();
    }

    modified = true;
    if (!isApplyingUndoRedo) {
        undoManager.record(EditCommand::makeReplaceText(row, col, oldText, replacement));
    }
}

void Document::undo() {
    EditCommand cmd;
    if (!undoManager.popUndo(cmd)) {
        return;
    }

    UndoGuard guard(isApplyingUndoRedo);
    switch (cmd.type) {
        case EditType::INSERT_CHAR:
            setCursor(cmd.row, cmd.col + 1);
            deleteChar();
            break;

        case EditType::DELETE_CHAR:
            setCursor(cmd.row, cmd.col);
            insertChar(cmd.ch);
            break;

        case EditType::INSERT_NEWLINE:
            setCursor(cmd.row + 1, 0);
            deleteChar();
            break;

        case EditType::MERGE_LINES:
            setCursor(cmd.row, cmd.col);
            insertNewline();
            break;

        case EditType::REPLACE_TEXT:
            replaceText(cmd.row, cmd.col, static_cast<int>(cmd.newText.size()), cmd.oldText);
            break;
    }
}

void Document::redo() {
    EditCommand cmd;
    if (!undoManager.popRedo(cmd)) {
        return;
    }

    UndoGuard guard(isApplyingUndoRedo);
    switch (cmd.type) {
        case EditType::INSERT_CHAR:
            setCursor(cmd.row, cmd.col);
            insertChar(cmd.ch);
            break;

        case EditType::DELETE_CHAR:
            setCursor(cmd.row, cmd.col + 1);
            deleteChar();
            break;

        case EditType::INSERT_NEWLINE:
            setCursor(cmd.row, cmd.col);
            insertNewline();
            break;

        case EditType::MERGE_LINES:
            setCursor(cmd.row + 1, 0);
            deleteChar();
            break;

        case EditType::REPLACE_TEXT:
            replaceText(cmd.row, cmd.col, static_cast<int>(cmd.oldText.size()), cmd.newText);
            break;
    }
}

void Document::moveCursor(int dRow, int dCol) {
    setCursor(cursorRow + dRow, cursorCol + dCol);
}

void Document::setCursor(int row, int col) {
    if (row < 0) {
        row = 0;
    } else if (row >= lineCount) {
        row = lineCount - 1;
    }

    currLine = getNodeAt(row);
    cursorRow = row;
    cursorCol = col;
    syncCursorBuffer();
}

int Document::getCursorRow() const {
    return cursorRow;
}

int Document::getCursorCol() const {
    return cursorCol;
}

int Document::getLineCount() const {
    return lineCount;
}

std::string Document::getLineText(int row) const {
    LineNode* node = getNodeAt(row);
    if (node == nullptr) {
        return "";
    }
    return node->buffer.getText();
}

std::vector<std::string> Document::getAllLines() const {
    std::vector<std::string> lines;
    lines.reserve(static_cast<std::size_t>(lineCount));
    for (LineNode* node = head; node != nullptr; node = node->next) {
        lines.push_back(node->buffer.getText());
    }
    return lines;
}
