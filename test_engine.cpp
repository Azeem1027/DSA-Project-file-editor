#include "Document.h"
#include "GapBuffer.h"
#include "IDocument.h"
#include "UndoManager.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

static void testGapBuffer() {
    // Empty state
    GapBuffer empty;
    assert(empty.length() == 0);
    assert(empty.getCursorPos() == 0);
    assert(empty.getText() == "");
    assert(empty.deleteChar() == '\0');

    // Insert, move, mid-line insert & delete, clamping
    GapBuffer gb("helo");
    assert(gb.length() == 4);
    assert(gb.getCursorPos() == 4);
    assert(gb.getText() == "helo");

    gb.moveCursorTo(2);
    assert(gb.getCursorPos() == 2);
    gb.insertChar('l');
    assert(gb.getText() == "hello");
    assert(gb.getCursorPos() == 3);

    gb.moveCursorTo(-10);
    assert(gb.getCursorPos() == 0);
    assert(gb.deleteChar() == '\0');

    gb.moveCursorTo(999);
    assert(gb.getCursorPos() == 5);
    assert(gb.deleteChar() == 'o');
    assert(gb.getText() == "hell");

    // Multiple grow() resizes (> 16 -> 32 -> 64 -> 128)
    GapBuffer big;
    std::string expected;
    for (int i = 0; i < 120; ++i) {
        char c = static_cast<char>('a' + (i % 26));
        big.insertChar(c);
        expected.push_back(c);
    }
    assert(big.length() == 120);
    assert(big.getCursorPos() == 120);
    assert(big.getText() == expected);

    // splitRight()
    GapBuffer sp("abcdef");
    sp.moveCursorTo(2);
    std::string right = sp.splitRight();
    assert(right == "cdef");
    assert(sp.getText() == "ab");
    assert(sp.length() == 2);
    assert(sp.getCursorPos() == 2);
    assert(sp.splitRight() == "");

    // append() moves cursor to end, grows if needed, appends
    sp.moveCursorTo(1);
    sp.append("XYZ12345678901234567890");
    assert(sp.getText() == "abXYZ12345678901234567890");
    assert(sp.getCursorPos() == sp.length());

    // Rule of Three: deep copy constructor, copy assignment, self-assignment
    GapBuffer orig("initial");
    orig.moveCursorTo(4);
    GapBuffer copyCtor(orig);
    assert(copyCtor.getText() == "initial");
    assert(copyCtor.getCursorPos() == 4);
    copyCtor.insertChar('!');
    assert(orig.getText() == "initial");
    assert(copyCtor.getText() == "init!ial");

    GapBuffer assigned("old");
    assigned = orig;
    assert(assigned.getText() == "initial");
    assert(assigned.getCursorPos() == 4);
    assigned.deleteChar();
    assert(orig.getText() == "initial");
    assert(assigned.getText() == "iniial");

    GapBuffer& selfRef = orig;
    orig = selfRef;
    assert(orig.getText() == "initial");
    assert(orig.getCursorPos() == 4);

    std::cout << "[PASS] testGapBuffer\n";
}

static void testUndoManagerStandalone() {
    UndoManager um;
    EditCommand out;
    assert(!um.canUndo());
    assert(!um.canRedo());
    assert(!um.popUndo(out));
    assert(!um.popRedo(out));

    um.record(EditCommand::makeInsertChar(0, 0, 'a'));
    um.record(EditCommand::makeInsertChar(0, 1, 'b'));
    assert(um.canUndo());
    assert(!um.canRedo());

    assert(um.popUndo(out));
    assert(out.type == EditType::INSERT_CHAR && out.ch == 'b');
    assert(um.canRedo());

    // Recording a new edit must clear redoStack
    um.record(EditCommand::makeInsertChar(0, 1, 'c'));
    assert(!um.canRedo());

    um.clear();
    assert(!um.canUndo());
    assert(!um.canRedo());

    std::cout << "[PASS] testUndoManagerStandalone\n";
}

static void testDocumentBasicsAndCursor() {
    Document doc;
    IDocument* iface = &doc;

    // Empty invariant on startup
    assert(iface->getLineCount() == 1);
    assert(iface->getLineText(0) == "");
    assert(iface->getLineText(-1) == "");
    assert(iface->getLineText(5) == "");
    assert(iface->getCursorRow() == 0);
    assert(iface->getCursorCol() == 0);
    assert(!iface->isModified());

    // Typing and mid-line edits
    const std::string word = "world";
    for (char c : word) {
        iface->insertChar(c);
    }
    assert(iface->isModified());
    assert(iface->getLineText(0) == "world");
    assert(iface->getCursorCol() == 5);

    iface->setCursor(0, 0);
    for (char c : std::string("hello ")) {
        iface->insertChar(c);
    }
    assert(iface->getLineText(0) == "hello world");
    assert(iface->getCursorCol() == 6);

    // Cursor clamping
    iface->moveCursor(-5, -100);
    assert(iface->getCursorRow() == 0);
    assert(iface->getCursorCol() == 0);

    iface->moveCursor(100, 500);
    assert(iface->getCursorRow() == 0);
    assert(iface->getCursorCol() == 11);

    iface->setCursor(-1, 3);
    assert(iface->getCursorRow() == 0);
    assert(iface->getCursorCol() == 3);

    iface->setCursor(99, 99);
    assert(iface->getCursorRow() == 0);
    assert(iface->getCursorCol() == 11);

    std::vector<std::string> all = iface->getAllLines();
    assert(all.size() == 1 && all[0] == "hello world");

    std::cout << "[PASS] testDocumentBasicsAndCursor\n";
}

static void testDocumentMultiLineAndUndoRedo() {
    Document doc;

    // Safe no-op at (0, 0)
    doc.deleteChar();
    assert(doc.getLineCount() == 1);
    assert(!doc.isModified());
    doc.undo();
    doc.redo();

    // Build: "abcdef" -> split at col 3 -> "abc", "def"
    for (char c : std::string("abcdef")) {
        doc.insertChar(c);
    }
    doc.setCursor(0, 3);
    doc.insertNewline();
    assert(doc.getLineCount() == 2);
    assert(doc.getLineText(0) == "abc");
    assert(doc.getLineText(1) == "def");
    assert(doc.getCursorRow() == 1);
    assert(doc.getCursorCol() == 0);

    // Insert newline at start of line 1 -> "abc", "", "def"
    doc.insertNewline();
    assert(doc.getLineCount() == 3);
    assert(doc.getLineText(1) == "");
    assert(doc.getLineText(2) == "def");
    assert(doc.getCursorRow() == 2);
    assert(doc.getCursorCol() == 0);

    // Insert newline at end of line 2 -> "abc", "", "def", ""
    doc.moveCursor(0, 3);
    doc.insertNewline();
    assert(doc.getLineCount() == 4);
    assert(doc.getLineText(3) == "");
    assert(doc.getCursorRow() == 3);

    // Backspace on line 3 (tail) merges onto line 2 -> "abc", "", "def"
    doc.deleteChar();
    assert(doc.getLineCount() == 3);
    assert(doc.getCursorRow() == 2);
    assert(doc.getCursorCol() == 3);
    assert(doc.getLineText(2) == "def");

    // Backspace at start of line 2 merges onto empty line 1 -> "abc", "def"
    doc.setCursor(2, 0);
    doc.deleteChar();
    assert(doc.getLineCount() == 2);
    assert(doc.getCursorRow() == 1);
    assert(doc.getCursorCol() == 0);
    assert(doc.getLineText(1) == "def");

    // Delete char mid-line
    doc.setCursor(1, 2);
    doc.deleteChar(); // deletes 'e' -> "df"
    assert(doc.getLineText(1) == "df");
    assert(doc.getCursorCol() == 1);

    // Undo deleteChar -> "def"
    doc.undo();
    assert(doc.getLineText(1) == "def");
    assert(doc.getCursorRow() == 1 && doc.getCursorCol() == 2);

    // Undo merge of line 2 onto line 1 -> "abc", "", "def"
    doc.undo();
    assert(doc.getLineCount() == 3);
    assert(doc.getLineText(1) == "");
    assert(doc.getLineText(2) == "def");
    assert(doc.getCursorRow() == 2 && doc.getCursorCol() == 0);

    // Undo merge of tail -> "abc", "", "def", ""
    doc.undo();
    assert(doc.getLineCount() == 4);
    assert(doc.getLineText(3) == "");

    // Redo back through the chain
    doc.redo(); // merges tail back
    assert(doc.getLineCount() == 3);
    doc.redo(); // merges line 2 onto line 1
    assert(doc.getLineCount() == 2);
    assert(doc.getLineText(1) == "def");
    doc.redo(); // deletes 'e'
    assert(doc.getLineText(1) == "df");

    // New edit clears redo stack after an undo
    doc.undo(); // back to "def"
    doc.setCursor(1, 3);
    doc.insertChar('!');
    assert(doc.getLineText(1) == "def!");
    doc.redo(); // must be no-op
    assert(doc.getLineText(1) == "def!");

    // Undo everything back to empty document
    for (int i = 0; i < 20; ++i) {
        doc.undo();
    }
    assert(doc.getLineCount() == 1);
    assert(doc.getLineText(0) == "");
    assert(doc.getCursorRow() == 0);
    assert(doc.getCursorCol() == 0);

    std::cout << "[PASS] testDocumentMultiLineAndUndoRedo\n";
}

static void testReplaceTextAndSearchReplaceAll() {
    Document doc;
    for (char c : std::string("foo bar foo baz foo")) {
        doc.insertChar(c);
    }

    // Cursor is at end (col 19)
    assert(doc.getCursorCol() == 19);

    // Shorter -> longer: replace "bar" (col 4, len 3) with "quux_long"
    doc.replaceText(0, 4, 3, "quux_long");
    assert(doc.getLineText(0) == "foo quux_long foo baz foo");
    assert(doc.getCursorCol() == 19); // still within bounds (len 25)

    // Undo and redo
    doc.undo();
    assert(doc.getLineText(0) == "foo bar foo baz foo");
    doc.redo();
    assert(doc.getLineText(0) == "foo quux_long foo baz foo");
    doc.undo();

    // Longer -> shorter on active line shrinks line below cursorCol -> must re-clamp cursorCol!
    doc.setCursor(0, 19);
    doc.replaceText(0, 8, 11, "x"); // "foo bar x" (len 9)
    assert(doc.getLineText(0) == "foo bar x");
    assert(doc.getCursorCol() == 9);
    doc.insertChar('!');
    assert(doc.getLineText(0) == "foo bar x!");

    // Simulate SearchEngine::replaceAll back-to-front on same line
    Document doc2;
    for (char c : std::string("cat and cat and cat")) {
        doc2.insertChar(c);
    }
    // Matches at cols 16, 8, 0 ("cat" -> "tiger")
    doc2.replaceText(0, 16, 3, "tiger");
    doc2.replaceText(0, 8, 3, "tiger");
    doc2.replaceText(0, 0, 3, "tiger");
    assert(doc2.getLineText(0) == "tiger and tiger and tiger");

    doc2.undo();
    assert(doc2.getLineText(0) == "cat and tiger and tiger");
    doc2.undo();
    assert(doc2.getLineText(0) == "cat and cat and tiger");
    doc2.undo();
    assert(doc2.getLineText(0) == "cat and cat and cat");
    doc2.redo();
    doc2.redo();
    doc2.redo();
    assert(doc2.getLineText(0) == "tiger and tiger and tiger");

    // Out-of-bounds safety
    doc2.replaceText(-1, 0, 2, "nope");
    doc2.replaceText(5, 0, 2, "nope");
    assert(doc2.getLineText(0) == "tiger and tiger and tiger");

    std::cout << "[PASS] testReplaceTextAndSearchReplaceAll\n";
}

static void testFileIO() {
    const std::string missingFile = "tmp_does_not_exist_12345.txt";
    const std::string emptyFile = "tmp_empty_test.txt";
    const std::string crlfFile = "tmp_crlf_test.txt";
    const std::string roundTripFile = "tmp_roundtrip_test.txt";

    // Ensure clean slate
    std::remove(missingFile.c_str());

    // 1. Non-existent file -> returns false, 1 empty line, cursor (0,0), !isModified
    Document doc;
    doc.insertChar('x');
    assert(doc.isModified());
    assert(!doc.loadFromFile(missingFile));
    assert(doc.getLineCount() == 1);
    assert(doc.getLineText(0) == "");
    assert(doc.getCursorRow() == 0);
    assert(doc.getCursorCol() == 0);
    assert(!doc.isModified());

    // 2. Empty 0-byte file -> returns true, 1 empty line
    {
        std::ofstream out(emptyFile, std::ios::binary);
    }
    assert(doc.loadFromFile(emptyFile));
    assert(doc.getLineCount() == 1);
    assert(doc.getLineText(0) == "");
    assert(!doc.isModified());

    // 3. CRLF file -> returns true, '\r' stripped from every line
    {
        std::ofstream out(crlfFile, std::ios::binary);
        out << "first line\r\nsecond line\r\nthird line";
    }
    assert(doc.loadFromFile(crlfFile));
    assert(doc.getLineCount() == 3);
    assert(doc.getLineText(0) == "first line");
    assert(doc.getLineText(1) == "second line");
    assert(doc.getLineText(2) == "third line");
    assert(doc.getCursorRow() == 0);
    assert(doc.getCursorCol() == 0);
    assert(!doc.isModified());

    // Verify no '\r' remains anywhere
    for (const std::string& line : doc.getAllLines()) {
        assert(line.find('\r') == std::string::npos);
    }

    // 4. Save -> Reload round-trip (including blank middle line)
    doc.setCursor(1, 6);
    doc.insertNewline(); // splits "second line" -> "second", " line"
    doc.setCursor(1, 6);
    doc.insertNewline(); // adds empty line between "second" and " line"
    assert(doc.isModified());
    assert(doc.getLineCount() == 5);
    std::vector<std::string> expectedLines = doc.getAllLines();

    assert(doc.saveToFile(roundTripFile));
    assert(!doc.isModified());

    Document reloaded;
    assert(reloaded.loadFromFile(roundTripFile));
    assert(!reloaded.isModified());
    assert(reloaded.getLineCount() == 5);
    assert(reloaded.getAllLines() == expectedLines);

    // Undo stack must be cleared on load
    reloaded.undo();
    assert(reloaded.getAllLines() == expectedLines);

    // Clean up temporary files
    std::remove(emptyFile.c_str());
    std::remove(crlfFile.c_str());
    std::remove(roundTripFile.c_str());

    std::cout << "[PASS] testFileIO\n";
}

int main() {
    testGapBuffer();
    testUndoManagerStandalone();
    testDocumentBasicsAndCursor();
    testDocumentMultiLineAndUndoRedo();
    testReplaceTextAndSearchReplaceAll();
    testFileIO();

    std::cout << "\nALL PART A ENGINE TESTS PASSED SUCCESSFULLY.\n";
    return 0;
}
