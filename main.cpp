#include "Renderer.h"
#include <conio.h>   // for _getch()
#include <iostream>
#include <string>

// #include "MockDocument.h"
#include "Document.h"

using namespace std;
int main(int argc, char* argv[]) {
    string filename = (argc > 1) ? argv[1] : "untitled.cpp";

    // MERGE SWAP (Change MockDocument -> Document at merge)
    // MockDocument doc;
    Document doc;

    if (argc > 1) {
        doc.loadFromFile(filename);
    }

    Renderer renderer(15); // 15 visible code lines
    string statusMsg = "Ready";
    bool running = true;

    // 2. Main Editor Loop: Draw  Wait for Key  Update Document
    while (running) {
        renderer.render(doc, filename, statusMsg);
        statusMsg.clear(); 

        int ch = _getch(); 


        if (ch == 0 || ch == 224) {
            int arrow = _getch();
            switch (arrow) {
                case 72: doc.moveCursor(-1, 0); break; // Up Arrow
                case 80: doc.moveCursor(1, 0);  break; // Down Arrow
                case 75: doc.moveCursor(0, -1); break; // Left Arrow
                case 77: doc.moveCursor(0, 1);  break; // Right Arrow
            }
            continue;
        }

        // Control shortcuts & editing keys
        switch (ch) {
            case 17: // Ctrl+Q (Quit)
                running = false;
                break;

            case 19: // Ctrl+S (Save)
                if (doc.saveToFile(filename)) {
                    statusMsg = "Saved to " + filename;
                } else {
                    statusMsg = "Error saving file!";
                }
                break;

            case 26: // Ctrl+Z (Undo)
                doc.undo();
                statusMsg = "Undo";
                break;

            case 25: // Ctrl+Y (Redo)
                doc.redo();
                statusMsg = "Redo";
                break;

            case 6:  // Ctrl+F (Find - will connect to SearchEngine next)
                statusMsg = "SearchEngine not connected yet!";
                break;

            case 13: // Enter
                doc.insertNewline();
                break;

            case 8:  // Backspace
                doc.deleteChar();
                break;

            case 9:  // Tab (insert 4 spaces; later accepts Trie autocomplete)
                for (int i = 0; i < 4; i++) doc.insertChar(' ');
                break;

            default:
                // Printable ASCII characters (space through '~')
                if (ch >= 32 && ch <= 126) {
                    doc.insertChar(static_cast<char>(ch));
                }
                break;
        }
    }

    // Clear screen cleanly before returning to PowerShell
    cout << "\033[2J\033[H" << std::flush;
    return 0;
}