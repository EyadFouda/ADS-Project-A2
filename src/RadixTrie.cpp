#include "RadixTrie.h"

RadixNode::RadixNode() {
    isEndOfWord = false;
    frequency = 0;
    topKSize = 0;

    for (int i = 0; i < 26; i++) {
        children[i] = nullptr;
    }
}

// The root has an empty label.
RadixTrie::RadixTrie() {
    root = new RadixNode();
}

RadixTrie::~RadixTrie() {
    destroyTree(root);
}

// Deletes a node and everything under it.
void RadixTrie::destroyTree(RadixNode* node) {
    if (node == nullptr) {
        return;
    }

    for (int i = 0; i < 26; i++) {
        destroyTree(node->children[i]);
    }

    delete node;
}

// 'a' -> 0, 'b' -> 1, ... and -1 for anything else.
int RadixTrie::getIndex(char c) const {
    if (c < 'a' || c > 'z') {
        return -1;
    }

    return c - 'a';
}

// A word is valid if it is not empty and only has letters a-z.
bool RadixTrie::isValidWord(const string& word) const {
    if (word.empty()) {
        return false;
    }

    for (int i = 0; i < (int)word.length(); i++) {
        if (getIndex(word[i]) == -1) {
            return false;
        }
    }

    return true;
}

// Compares word from position start with label, letter by letter,
// and returns how many letters match before the first difference.
// Example: word = "tester", start = 2, label = "stop" -> "st" matches -> 2
int RadixTrie::commonPrefixLength(const string& word, int start, const string& label) const {
    int count = 0;

    while (start + count < (int)word.length() &&
           count < (int)label.length() &&
           word[start + count] == label[count]) {
        count++;
    }

    return count;
}
