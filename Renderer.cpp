#include "Renderer.h"
#include <cctype>
#include <iostream>

using namespace std;
// ANSI color codes 
const string RESET   = "\033[0m";
const string BLUE    = "\033[34m";   // Keywords  colors like int, if, return
const string GREEN   = "\033[32m";   // Strings "hello"
const string GRAY    = "\033[90m";   // Comments // and line number
const string YELLOW  = "\033[33m";   // Autocomplete suggestion
const string INVERT  = "\033[7m";    // Status bar background

static bool isWordChar(char c) {
    return isalnum(static_cast<unsigned char>(c)) || c == '_';
}

Renderer::Renderer(int height) : topRow(0), viewportHeight(height) {
    keywords = {
        "int", "float", "double", "char", "bool", "void", "string",
        "if", "else", "for", "while", "do", "switch", "case", "break",
        "continue", "return", "class", "struct", "public", "private",
        "const", "static", "true", "false", "using", "namespace", "include"
    };
}

string Renderer::highlightLine(const string& line) const {
    string result;
    int n = static_cast<int>(line.size());
    int i = 0;

    while (i < n) {
        // Single line comment
        if (i + 1 < n && line[i] == '/' && line[i + 1] == '/') {
            result += GRAY + line.substr(i) + RESET;
            break;
        }

        if (line[i] == '"') {
            int start = i++;
            while (i < n && line[i] != '"') {
                if (line[i] == '\\' && i + 1 < n) i++;
                i++;
            }
            if (i < n) i++; 
            result += GREEN + line.substr(start, i - start) + RESET;
            continue;
        }

        if (isWordChar(line[i])) {
            int start = i;
            while (i < n && isWordChar(line[i])) i++;
            string word = line.substr(start, i - start);

            if (keywords.count(word)) {
                result += BLUE + word + RESET;
            } else {
                result += word;
            }
            continue;
        }

        // 4. Any other character (spaces, brackets, operators)
        result += line[i++];
    }

    return result;
}

void Renderer::render(const IDocument& doc,
                      const string& filename,
                      const string& statusMsg,
                      const string& suggestion) {
    int cursorRow = doc.getCursorRow();
    int cursorCol = doc.getCursorCol();
    int totalLines = doc.getLineCount();

    // Keep the cursor inside the visible window (basic scrolling)
    if (cursorRow < topRow) {
        topRow = cursorRow;
    } else if (cursorRow >= topRow + viewportHeight) {
        topRow = cursorRow - viewportHeight + 1;
    }

    // Build fame
    string frame;
    frame += "\033[2J\033[H"; // Clear screen and jump to top-left (Row 1, Col 1)

    // 1. Draw visible code lines
    for (int i = 0; i < viewportHeight; i++) {
        int fileRow = topRow + i;
        if (fileRow < totalLines) {
            // 4-character right-aligned line number + " | " (total width = 7)
            string num =to_string(fileRow + 1);
            while (num.size() < 4) num = " " + num;
            frame += GRAY + num + " | " + RESET;

            frame += highlightLine(doc.getLineText(fileRow));

            // If an autocomplete suggestion exists, show it on the cursor's line
            if (fileRow == cursorRow && !suggestion.empty()) {
                frame += YELLOW + "  [Tab: " + suggestion + "]" + RESET;
            }
        } else {
            frame += GRAY + "   ~ |" + RESET;
        }
        frame += "\n";
    }

    // Draw Status Bar
    string modTag = doc.isModified() ? " [Modified]" : "";
    string status = " FILE: " + filename + modTag
                       + " | Ln " + to_string(cursorRow + 1)
                       + ", Col " + to_string(cursorCol + 1);
    if (!statusMsg.empty()) {
        status += " | " + statusMsg;
    }
    frame += INVERT + status + " " + RESET + "\n";

    frame += " ^S Save   ^Z Undo   ^Y Redo   ^F Find   Tab Autocomplete   ^Q Quit";

    // 4. Move the real blinking cursor to the right spot (1-based ANSI coordinates)
    int screenRow = (cursorRow - topRow) + 1;
    int screenCol = cursorCol + 8; // 7 chars for "   1 | " + 1 for 1-based indexing
    frame += "\033[" + to_string(screenRow) + ";" + to_string(screenCol) + "H";

    cout << frame << flush;
}