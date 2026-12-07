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

// Follows the word down the trie. Each child's whole label must match.
bool RadixTrie::search(const string& word) const {
    if (!isValidWord(word)) {
        return false;
    }

    const RadixNode* current = root;
    int pos = 0;   // how many letters of word we have matched so far

    while (pos < (int)word.length()) {
        const RadixNode* child = current->children[getIndex(word[pos])];

        if (child == nullptr) {
            return false;
        }

        int matched = commonPrefixLength(word, pos, child->label);

        // The word ran out or differs in the middle of the label.
        if (matched < (int)child->label.length()) {
            return false;
        }

        pos += matched;
        current = child;
    }

    return current->isEndOfWord;
}

// Like search, but the prefix is allowed to end in the middle of a label.
// Example: prefix "tes" ends inside the label "st" of the node for "test",
// so all words starting with "tes" are under that node.
RadixNode* RadixTrie::findPrefixNode(const string& prefix) const {
    RadixNode* current = root;
    int pos = 0;

    while (pos < (int)prefix.length()) {
        int index = getIndex(prefix[pos]);

        if (index == -1 || current->children[index] == nullptr) {
            return nullptr;
        }

        RadixNode* child = current->children[index];
        int matched = commonPrefixLength(prefix, pos, child->label);

        // All of the prefix is used up, maybe in the middle of the label.
        if (pos + matched == (int)prefix.length()) {
            return child;
        }

        // A letter differs before the label ends.
        if (matched < (int)child->label.length()) {
            return nullptr;
        }

        pos += matched;
        current = child;
    }

    return current;   // empty prefix -> root
}

bool RadixTrie::startsWith(const string& prefix) const {
    if (prefix.empty()) {
        return true;
    }

    return findPrefixNode(prefix) != nullptr;
}
