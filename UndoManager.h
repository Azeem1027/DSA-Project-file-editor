#pragma once
#include <stack>
#include <string>

enum class EditType {
    INSERT_CHAR,
    DELETE_CHAR,
    INSERT_NEWLINE,
    MERGE_LINES,
    REPLACE_TEXT
};

struct EditCommand {
    EditType type = EditType::INSERT_CHAR;
    int row = 0;
    int col = 0;
    char ch = '\0';
    std::string oldText;
    std::string newText;

    static EditCommand makeInsertChar(int r, int c, char inserted) {
        EditCommand cmd;
        cmd.type = EditType::INSERT_CHAR;
        cmd.row = r;
        cmd.col = c;
        cmd.ch = inserted;
        return cmd;
    }

    static EditCommand makeDeleteChar(int r, int c, char deleted) {
        EditCommand cmd;
        cmd.type = EditType::DELETE_CHAR;
        cmd.row = r;
        cmd.col = c;
        cmd.ch = deleted;
        return cmd;
    }

    static EditCommand makeInsertNewline(int r, int c) {
        EditCommand cmd;
        cmd.type = EditType::INSERT_NEWLINE;
        cmd.row = r;
        cmd.col = c;
        return cmd;
    }

    static EditCommand makeMergeLines(int upperRow, int joinCol) {
        EditCommand cmd;
        cmd.type = EditType::MERGE_LINES;
        cmd.row = upperRow;
        cmd.col = joinCol;
        return cmd;
    }

    static EditCommand makeReplaceText(int r, int c,
                                       const std::string& oldStr,
                                       const std::string& newStr) {
        EditCommand cmd;
        cmd.type = EditType::REPLACE_TEXT;
        cmd.row = r;
        cmd.col = c;
        cmd.oldText = oldStr;
        cmd.newText = newStr;
        return cmd;
    }
};

/**
 * @brief Stack-based Undo/Redo history manager using the Command pattern.
 *
 * Every push/pop operation runs in O(1) time.
 */
class UndoManager {
private:
    std::stack<EditCommand> undoStack;
    std::stack<EditCommand> redoStack;

public:
    void record(const EditCommand& cmd);

    bool canUndo() const;
    bool canRedo() const;
    void clear();

    /**
     * @brief Pops the top command from undoStack and pushes it onto redoStack.
     * @return true if a command was popped, false if undoStack was empty.
     */
    bool popUndo(EditCommand& out);

    /**
     * @brief Pops the top command from redoStack and pushes it onto undoStack.
     * @return true if a command was popped, false if redoStack was empty.
     */
    bool popRedo(EditCommand& out);
};
