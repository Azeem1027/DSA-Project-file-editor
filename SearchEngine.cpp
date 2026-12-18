#include "SearchEngine.h"
#include <cctype>

using namespace std;
static bool isIdentChar(char c) {
    return isalnum(static_cast<unsigned char>(c)) || c == '_';
}

SearchEngine::SearchEngine() {
    root = new TrieNode();
}

SearchEngine::~SearchEngine() {
    deleteTrie(root);
}

void SearchEngine::deleteTrie(TrieNode* node) {
    if (!node) return;
    for (auto& pair : node->children) {
        deleteTrie(pair.second);
    }
    delete node;
}

//KMP ALGORITHM 

// Builds LPS table in O(M) time
vector<int> SearchEngine::buildLPS(const string& pattern) const {
    int m = static_cast<int>(pattern.size());
    vector<int> lps(m, 0);
    int len = 0; // Length of previous longest prefix suffix
    int i = 1;
    // len is pre and i is suff
    while (i < m) {
        if (pattern[i] == pattern[len]) {
            len++;
            lps[i] = len;
            i++;
        } else if (len != 0) {
            len = lps[len - 1]; // Fall back without moving i backward
        } else {
            lps[i] = 0;
            i++;
        }
    }
    return lps;
}

// Searche one line in O  N + M worst case
vector<int> SearchEngine::kmpSearchLine(const string& text,const string& pattern,bool allowOverlap) const {
    vector<int> positions;
    int n = static_cast<int>(text.size());
    int m = static_cast<int>(pattern.size());
    if (m == 0 || m > n) return positions;

    std::vector<int> lps = buildLPS(pattern);
    int i = 0; // Index for text
    int j = 0; // Index for pattern

    while (i < n) {
        if (text[i] == pattern[j]) {
            i++;
            j++;
        }

        if (j == m) {
            positions.push_back(i - m);
            j = allowOverlap ? lps[j - 1] : 0;     // used in find all and replace all 
        } else if (i < n && text[i] != pattern[j]) {
            if (j != 0) {
                j = lps[j - 1];
            } else {
                i++;
            }
        }
    }
    return positions;
}

vector<SearchMatch> SearchEngine::findAll(const IDocument& doc,const string& pattern) const {vector<SearchMatch> matches;
    if (pattern.empty()) return matches;

    vector<string> lines = doc.getAllLines();
    for (int row = 0; row < static_cast<int>(lines.size()); row++) {
        std::vector<int> cols = kmpSearchLine(lines[row], pattern, true);
        for (int col : cols) {
            matches.push_back({row, col});
        }
    }
    return matches;
}

int SearchEngine::replaceAll(IDocument& doc, const string& pattern, const string& replacement) const {
    if (pattern.empty()) return 0;

    vector<SearchMatch> matches;
    vector<string> lines = doc.getAllLines();
    for (int row = 0; row < static_cast<int>(lines.size()); row++) {
        // Non overlapping matches so replacements dont collide
        vector<int> cols = kmpSearchLine(lines[row], pattern, false);
        for (int col : cols) {
            matches.push_back({row, col});
        }
    }

    // Replace from back to front so earlier column indices never shift!
    int patLen = static_cast<int>(pattern.size());
    for (int i = static_cast<int>(matches.size()) - 1; i >= 0; i--) {
        doc.replaceText(matches[i].row, matches[i].col, patLen, replacement);
    }

    return static_cast<int>(matches.size());
}

//  PART 2 TRIE AUTOCOMPLETE 

void SearchEngine::insertWord(const string& word) {
    if (word.empty()) return;
    TrieNode* curr = root;
    for (char c : word) {
        if (curr->children.find(c) == curr->children.end()) {
            curr->children[c] = new TrieNode();
        }
        curr = curr->children[c];
    }
    curr->isEndOfWord = true;
}

void SearchEngine::rebuildIndex(const IDocument& doc) {
    deleteTrie(root);
    root = new TrieNode();
    static const vector<string> defaultKeywords = {
        "int", "float", "double", "char", "bool", "void", "string", "vector",
        "if", "else", "for", "while", "switch", "case", "break", "continue",
        "return", "class", "struct", "public", "private", "const", "static",
        "true", "false", "using", "namespace", "include", "iostream", "cout", "endl"
    };
    for (const string& kw : defaultKeywords) {
        insertWord(kw);
    }

    // 2. Index every identifier/word currently inside the document
    for (const std::string& line : doc.getAllLines()) {
        int n = static_cast<int>(line.size());
        int i = 0;
        while (i < n) {
            if (isIdentChar(line[i])) {
                int start = i;
                while (i < n && isIdentChar(line[i])) i++;
                std::string word = line.substr(start, i - start);
                if (word.size() >= 2) {
                    insertWord(word);
                }
            } else {
                i++;
            }
        }
    }
}

void SearchEngine::collectWords(TrieNode* node, std::string& current,vector<string>& results,int maxResults) const {
    if (!node || static_cast<int>(results.size()) >= maxResults) return;

    if (node->isEndOfWord) {
        results.push_back(current);
        if (static_cast<int>(results.size()) >= maxResults) return;
    }

    for (const auto& pair : node->children) {
        current.push_back(pair.first);
        collectWords(pair.second, current, results, maxResults);
        current.pop_back(); // Backtrack
    }
}

vector<string> SearchEngine::getSuggestions(const string& prefix, int maxResults) const {
    vector<string> results;
    if (prefix.empty()) return results;

    // Walk down the Trie along the prefix characters
    TrieNode* curr = root;
    for (char c : prefix) {
        auto it = curr->children.find(c);
        if (it == curr->children.end()) {
            return results; // Prefix not found in Trie
        }
        curr = it->second;
    }

    string current = prefix;
    collectWords(curr, current, results, maxResults);
    return results;
}

string SearchEngine::getBestSuggestion(const std::string& prefix) const {
    vector<string> matches = getSuggestions(prefix, 5);
    for (const string& word : matches) {
        // Only suggest words strictly longer than what the user already typed
        if (word.size() > prefix.size()) {
            return word;
        }
    }
    return "";
}