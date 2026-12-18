#pragma once
#include "IDocument.h"
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

struct SearchMatch {
    int row;
    int col;
};

class SearchEngine {
private:
    // Trie Node  Tree where each edge is a character
    struct TrieNode {
        unordered_map<char, TrieNode*> children;
        bool isEndOfWord = false;
    };

    TrieNode* root;

    // KMP helpers
    vector<int> buildLPS(const string& pattern) const;
    vector<int> kmpSearchLine(const string& text, const string& pattern,bool allowOverlap = true) const;

    // Trie helpers
    void deleteTrie(TrieNode* node);
    void collectWords(TrieNode* node, string& current,vector<string>& results, int maxResults) const;

public:
    SearchEngine();
    ~SearchEngine();

    // Prevent accidental shallow copying of the Trie pointer
    SearchEngine(const SearchEngine&) = delete;
    SearchEngine& operator=(const SearchEngine&) = delete;

    //  KMP Find and Replace
    vector<SearchMatch> findAll(const IDocument& doc,const string& pattern) const;
    int replaceAll(IDocument& doc,const string& pattern,const string& replacement) const;

    //  Trie Autocomplete
    void insertWord(const string& word);
    void rebuildIndex(const IDocument& doc);
    vector<string> getSuggestions(const string& prefix,int maxResults = 5) const;
    string getBestSuggestion(const string& prefix) const;
};