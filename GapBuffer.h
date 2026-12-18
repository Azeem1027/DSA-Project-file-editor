#pragma once
#include <string>

/**
 * @brief Dynamic char-array Gap Buffer for a single line of text.
 *
 * Layout: [Text Before Cursor | Empty Gap | Text After Cursor]
 *   - Text before cursor: buffer[0 .. gapStart - 1]
 *   - Empty gap:          buffer[gapStart .. gapEnd - 1]
 *   - Text after cursor:  buffer[gapEnd .. capacity - 1]
 *
 * Complexities:
 *   - insertChar / deleteChar: O(1) amortized
 *   - moveCursorTo(pos):       O(|pos - gapStart|)
 *   - grow(minNeededGap):      O(N) worst-case, O(1) amortized
 */
class GapBuffer {
private:
    static constexpr int INITIAL_CAPACITY = 16;

    char* buffer;
    int capacity;
    int gapStart;
    int gapEnd;

    /**
     * @brief Doubles buffer capacity until the gap holds at least minNeededGap bytes.
     */
    void grow(int minNeededGap);

public:
    GapBuffer();
    explicit GapBuffer(const std::string& initialText);

    // Rule of Three: destructor, deep copy constructor, deep copy assignment
    ~GapBuffer();
    GapBuffer(const GapBuffer& other);
    GapBuffer& operator=(const GapBuffer& other);

    void insertChar(char c);
    char deleteChar();
    void moveCursorTo(int pos);

    std::string splitRight();
    void append(const std::string& text);

    int length() const;
    int getCursorPos() const;
    std::string getText() const;
};
