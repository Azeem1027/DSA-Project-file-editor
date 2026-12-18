#include "GapBuffer.h"
#include <cstring>

GapBuffer::GapBuffer()
    : buffer(new char[INITIAL_CAPACITY]),
      capacity(INITIAL_CAPACITY),
      gapStart(0),
      gapEnd(INITIAL_CAPACITY) {}

GapBuffer::GapBuffer(const std::string& initialText) {
    int len = static_cast<int>(initialText.size());
    capacity = INITIAL_CAPACITY;
    while (capacity < len) {
        capacity *= 2;
    }

    buffer = new char[capacity];
    if (len > 0) {
        std::memcpy(buffer, initialText.data(), static_cast<std::size_t>(len));
    }
    gapStart = len;
    gapEnd = capacity;
}

GapBuffer::~GapBuffer() {
    delete[] buffer;
}

GapBuffer::GapBuffer(const GapBuffer& other)
    : buffer(new char[other.capacity]),
      capacity(other.capacity),
      gapStart(other.gapStart),
      gapEnd(other.gapEnd) {
    // Copy prefix [0, gapStart)
    if (gapStart > 0) {
        std::memcpy(buffer, other.buffer, static_cast<std::size_t>(gapStart));
    }
    // Copy suffix [gapEnd, capacity)
    int afterLen = capacity - gapEnd;
    if (afterLen > 0) {
        std::memcpy(buffer + gapEnd, other.buffer + gapEnd, static_cast<std::size_t>(afterLen));
    }
}

GapBuffer& GapBuffer::operator=(const GapBuffer& other) {
    if (this == &other) {
        return *this;
    }

    char* newBuffer = new char[other.capacity];
    if (other.gapStart > 0) {
        std::memcpy(newBuffer, other.buffer, static_cast<std::size_t>(other.gapStart));
    }
    int afterLen = other.capacity - other.gapEnd;
    if (afterLen > 0) {
        std::memcpy(newBuffer + other.gapEnd, other.buffer + other.gapEnd,
                    static_cast<std::size_t>(afterLen));
    }

    delete[] buffer;
    buffer = newBuffer;
    capacity = other.capacity;
    gapStart = other.gapStart;
    gapEnd = other.gapEnd;

    return *this;
}

void GapBuffer::grow(int minNeededGap) {
    int currentGap = gapEnd - gapStart;
    if (currentGap >= minNeededGap) {
        return;
    }

    int currentLen = length();
    int newCapacity = (capacity > 0) ? capacity : INITIAL_CAPACITY;
    while (newCapacity - currentLen < minNeededGap) {
        newCapacity *= 2;
    }

    char* newBuffer = new char[newCapacity];
    // Preserve text before cursor at start of new buffer
    if (gapStart > 0) {
        std::memcpy(newBuffer, buffer, static_cast<std::size_t>(gapStart));
    }

    // Shift text after cursor to the end of new buffer, expanding the gap in between
    int afterLen = capacity - gapEnd;
    int newGapEnd = newCapacity - afterLen;
    if (afterLen > 0) {
        std::memcpy(newBuffer + newGapEnd, buffer + gapEnd, static_cast<std::size_t>(afterLen));
    }

    delete[] buffer;
    buffer = newBuffer;
    capacity = newCapacity;
    gapEnd = newGapEnd;
}

void GapBuffer::insertChar(char c) {
    if (gapStart == gapEnd) {
        grow(1);
    }
    buffer[gapStart++] = c;
}

char GapBuffer::deleteChar() {
    if (gapStart == 0) {
        return '\0';
    }
    return buffer[--gapStart];
}

void GapBuffer::moveCursorTo(int pos) {
    int len = length();
    if (pos < 0) {
        pos = 0;
    } else if (pos > len) {
        pos = len;
    }

    // Shift characters across the gap one step at a time: O(|pos - gapStart|)
    while (gapStart > pos) {
        buffer[--gapEnd] = buffer[--gapStart];
    }
    while (gapStart < pos) {
        buffer[gapStart++] = buffer[gapEnd++];
    }
}

std::string GapBuffer::splitRight() {
    int afterLen = capacity - gapEnd;
    std::string rightText;
    if (afterLen > 0) {
        rightText.assign(buffer + gapEnd, static_cast<std::size_t>(afterLen));
        gapEnd = capacity;
    }
    return rightText;
}

void GapBuffer::append(const std::string& text) {
    moveCursorTo(length());
    int addLen = static_cast<int>(text.size());
    if (addLen == 0) {
        return;
    }
    if (gapEnd - gapStart < addLen) {
        grow(addLen);
    }
    std::memcpy(buffer + gapStart, text.data(), static_cast<std::size_t>(addLen));
    gapStart += addLen;
}

int GapBuffer::length() const {
    return gapStart + (capacity - gapEnd);
}

int GapBuffer::getCursorPos() const {
    return gapStart;
}

std::string GapBuffer::getText() const {
    std::string result;
    int afterLen = capacity - gapEnd;
    result.reserve(static_cast<std::size_t>(gapStart + afterLen));
    if (gapStart > 0) {
        result.append(buffer, static_cast<std::size_t>(gapStart));
    }
    if (afterLen > 0) {
        result.append(buffer + gapEnd, static_cast<std::size_t>(afterLen));
    }
    return result;
}
