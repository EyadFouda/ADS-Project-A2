#ifndef RADIXTRIE_H
#define RADIXTRIE_H

#include <string>
#include "Heap.h"
#include "Trie.h"   // for Completion

using namespace std;

// A node in the radix trie. Unlike a normal trie node, it holds a whole
// piece of a word (label) instead of a single letter.
struct RadixNode {
    string label;              // letters on the edge into this node
    RadixNode* children[26];   // child is stored at the first letter of its label
    bool isEndOfWord;
    int frequency;
    Completion topK[5];        // top 5 words in this subtree
    int topKSize;

    RadixNode();
};

// Compressed trie: chains of nodes with only one child are merged into one node.
class RadixTrie {
private:
    RadixNode* root;

    int getIndex(char c) const;
    bool isValidWord(const string& word) const;

    // How many letters word (starting at start) and label have in common.
    int commonPrefixLength(const string& word, int start, const string& label) const;

    // Node whose subtree holds every word starting with prefix, or nullptr.
    RadixNode* findPrefixNode(const string& prefix) const;

    // Keeps the 5 most frequent words of a node in order (same as in Trie).
    void updateTopK(RadixNode* node, const string& word, int frequency);

    // Removes word under node. path is all the letters from the root to node.
    bool removeHelper(RadixNode* node, const string& word, int pos, string& path);

    bool topKContains(const RadixNode* node, const string& word) const;

    // Recalculates one node's top 5 from all the words under it.
    void rebuildTopK(RadixNode* node, string& path);

    // Puts every word under node into the heap.
    void collectWords(const RadixNode* node, string& path, Heap& heap) const;

    int countNodesHelper(const RadixNode* node) const;
    int countLettersHelper(const RadixNode* node) const;

    void destroyTree(RadixNode* node);

public:
    RadixTrie();
    ~RadixTrie();

    void insert(const string& word, int frequency = 1);
    void remove(const string& word);
    int autocomplete(const string& prefix, Completion results[], int maxResults) const;
    int countNodes() const;

    bool search(const string& word) const;
    bool startsWith(const string& prefix) const;

    // Puts the labels of the nodes visited to reach prefix into labels (root not included).
    // Returns how many nodes were visited, or -1 if no word starts with prefix.
    int getPath(const string& prefix, string labels[], int maxLabels) const;

    // Total letters in all labels. A standard trie has one node per letter.
    int countLabelLetters() const;
};

#endif
