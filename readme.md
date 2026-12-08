# Terminal-Based Code Editor (DSA Project) — Temporary Dev Guide

This is a temporary team guide for **Haider** and **Azeem** to build the C++ Terminal-Based Text/Code Editor completely independently and merge without conflicts.

---

## 1. Project Folder Structure & File Ownership

Neither partner edits the other's files. Only `IDocument.h` is shared and frozen on Day 1.

```text
cli-editor/
├── README.md                  # This temporary development guide
├── IDocument.h                # SHARED CONTRACT (Frozen on Day 1)
│
│   === HAIDER'S FILES (Core Editing Engine & History) ===
├── GapBuffer.h / .cpp         # Active line text buffer
├── UndoManager.h / .cpp       # Undo / Redo command history
├── Document.h / .cpp          # Multi-line document & File I/O (inherits IDocument)
├── test_engine.cpp            # Haider's private unit tests (not included in final build)
│
│   === AZEEM'S FILES (Search, Intelligence & Terminal UI) ===
├── SearchEngine.h / .cpp      # Find/Replace & Word Autocomplete
├── Renderer.h / .cpp          # Full-screen ANSI terminal rendering & syntax colors
├── main.cpp                   # Raw keyboard input loop & shortcut routing
└── MockDocument.h             # Azeem's temporary dummy class (swapped out at merge)
```

---

## 2. Data Structures & Algorithms by File

### Haider's Modules (Core Engine)
| File | Data Structure / Concept | Time Complexity | Responsibility |
| :--- | :--- | :--- | :--- |
| `GapBuffer.h/.cpp` | **Gap Buffer** (Dynamic Char Array with `gapStart` & `gapEnd`) | Insert/Delete: $O(1)$ amortized<br>Move cursor by $K$: $O(K)$ | Stores characters of a single line without shifting the entire array on every keystroke. Auto-expands when the gap is full. |
| `Document.h/.cpp` | **Doubly Linked List** of `GapBuffer` nodes + `<fstream>` | Insert/Delete newline: $O(1)$<br>Move Up/Down: $O(1)$ | Manages all lines of the file. Handles Enter (splits node), Backspace at col 0 (merges with previous node), cursor bounds, and loading/saving files. |
| `UndoManager.h/.cpp` | **Two Stacks** (`undoStack`, `redoStack`) | Push / Undo / Redo: $O(1)$ | Stores `EditCommand` structs (insert, delete, newline split/merge, replace) to reverse or reapply edits instantly. |

### Azeem's Modules (Search, UI & Controls)
| File | Data Structure / Concept | Time Complexity | Responsibility |
| :--- | :--- | :--- | :--- |
| `SearchEngine.h/.cpp` | **KMP Algorithm** (Prefix `lps[]` array) | Search: $O(N + M)$ | Fast Find & Replace across all lines of the document without $O(N \cdot M)$ brute-force slowdowns. |
| `SearchEngine.h/.cpp` | **Trie (Prefix Tree)** | Insert word: $O(L)$<br>Prefix lookup: $O(L + K)$ | Indexes all words in the file so typing a prefix suggests matching words (accepted via `Tab`). |
| `Renderer.h/.cpp` | **Hash Set** (`std::unordered_set`) + ANSI Escape Codes | Keyword lookup: $O(1)$ avg | Draws visible lines, line numbers, blinking cursor, and bottom shortcut bar. Checks tokens against C++ keywords to apply terminal colors. |
| `main.cpp` | **Raw Terminal I/O** (`_getch()` / `termios`) | $O(1)$ per keypress | Main editor loop: reads single keystrokes without pressing Enter and routes Arrows, `Ctrl+S`, `Ctrl+Z`, `Ctrl+Y`, `Ctrl+F`, `Tab`, and `Ctrl+Q`. |

*(Where $N$ = file length, $M$ = pattern length, $L$ = word length, $K$ = cursor distance or number of suggestions.)*

---

## 3. Shared Interface Contract (`IDocument.h`)

Both partners code against this exact abstract class. **Do not modify this file without agreeing first.**

```cpp
#pragma once
#include <string>
#include <vector>

class IDocument {
public:
    virtual ~IDocument() = default;

    // File I/O
    virtual bool loadFromFile(const std::string& filename) = 0;
    virtual bool saveToFile(const std::string& filename) = 0;
    virtual bool isModified() const = 0;

    // Editing (Haider's Document automatically pushes to UndoManager)
    virtual void insertChar(char c) = 0;
    virtual void deleteChar() = 0;
    virtual void insertNewline() = 0;
    virtual void replaceText(int row, int col, int length, const std::string& replacement) = 0;

    // Undo / Redo
    virtual void undo() = 0;
    virtual void redo() = 0;

    // Cursor (strictly 0-indexed)
    virtual void moveCursor(int dRow, int dCol) = 0;
    virtual void setCursor(int row, int col) = 0;
    virtual int getCursorRow() const = 0;
    virtual int getCursorCol() const = 0;

    // Read-only access for Azeem's Renderer & SearchEngine
    virtual int getLineCount() const = 0;
    virtual std::string getLineText(int row) const = 0;
    virtual std::vector<std::string> getAllLines() const = 0;
};
```

---

## 4. Independent Build & Test Commands

### Haider (Testing the Engine without UI)
```bash
g++ -std=c++17 test_engine.cpp Document.cpp GapBuffer.cpp UndoManager.cpp -o test_engine
```

### Azeem (Testing UI, KMP & Trie with `MockDocument.h`)
```bash
g++ -std=c++17 main.cpp SearchEngine.cpp Renderer.cpp -o editor_ui
```

---

## 5. Final Merge Steps

1. Place Haider's files (`GapBuffer`, `UndoManager`, `Document`) and Azeem's files (`SearchEngine`, `Renderer`, `main.cpp`) in the same folder alongside `IDocument.h`.
2. In `main.cpp`, swap the two lines for `MockDocument`:
   ```cpp
   // Replace:
   // #include "MockDocument.h"
   // MockDocument doc;

   // With:
   #include "Document.h"
   Document doc;
   ```
3. Compile the complete editor:
   ```bash
   g++ -std=c++17 main.cpp Document.cpp GapBuffer.cpp UndoManager.cpp SearchEngine.cpp Renderer.cpp -o editor
   ```

---

## 6. Team Rules (To Avoid Merge Bugs)

1. **0-Based Indexing Everywhere:** Row `0`, Col `0` is the top-left character. Only `Renderer` adds `+ 1` when displaying line numbers on screen.
2. **Non-Empty Document Guarantee:** Haider's `Document` must always contain at least 1 line (an empty `""` line for blank files) so `getLineText(0)` is always safe.
3. **No `std::cout` in Engine Files:** Haider's files (`GapBuffer`, `Document`, `UndoManager`) must never print to `cout`, as it will break Azeem's terminal screen layout.