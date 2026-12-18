#pragma once
#include "IDocument.h"
#include <string>
#include <unordered_set>

using namespace std;
class Renderer {
private:
    unordered_set<string> keywords; // Hash Table for O(1) keyword lookup
    int topRow;          // First line currently visible on screen (for scrolling)
    int viewportHeight;  // Number of text rows shown at once

    string highlightLine(const string& line) const;

public:
    Renderer(int height = 20);

    // Draws the entire editor screen using only IDocument
    void render(const IDocument& doc,
                const string& filename = "untitled.cpp",
                const string& statusMsg = "",
                const string& suggestion = "");
};