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

// Adds a word, or raises its frequency if it is already there.
void RadixTrie::insert(const string& word, int frequency) {
    if (!isValidWord(word) || frequency <= 0) {
        return;
    }

    RadixNode* current = root;
    int pos = 0;

    while (pos < (int)word.length()) {
        int index = getIndex(word[pos]);
        RadixNode* child = current->children[index];

        // Case 1: no child starts with this letter.
        // Make one new node that holds the rest of the word.
        if (child == nullptr) {
            RadixNode* leaf = new RadixNode();
            leaf->label = word.substr(pos);
            current->children[index] = leaf;

            current = leaf;
            pos = word.length();
            continue;
        }

        int matched = commonPrefixLength(word, pos, child->label);

        // Case 2: the whole label matches, so go down to the child.
        if (matched == (int)child->label.length()) {
            pos += matched;
            current = child;
            continue;
        }

        // Case 3: only part of the label matches, so split the child.
        // Example: child "test", new word "team" -> middle "te", child becomes "st".
        RadixNode* middle = new RadixNode();
        middle->label = child->label.substr(0, matched);
        child->label = child->label.substr(matched);
        middle->children[getIndex(child->label[0])] = child;

        // Middle has the same words under it as child, so copy child's top 5.
        for (int i = 0; i < child->topKSize; i++) {
            middle->topK[i] = child->topK[i];
        }
        middle->topKSize = child->topKSize;

        current->children[index] = middle;

        pos += matched;
        current = middle;
    }

    // current is now the node where the word ends.
    if (!current->isEndOfWord) {
        current->isEndOfWord = true;
        current->frequency = frequency;
    }
    else if (frequency > current->frequency) {
        current->frequency = frequency;
    }

    int actualFrequency = current->frequency;

    // Walk the word's path again and update the top 5 of every node on it.
    current = root;
    updateTopK(current, word, actualFrequency);
    pos = 0;

    while (pos < (int)word.length()) {
        current = current->children[getIndex(word[pos])];
        updateTopK(current, word, actualFrequency);
        pos += current->label.length();
    }
}

// Same as Trie::updateTopK: topK is sorted from highest to lowest frequency.
void RadixTrie::updateTopK(RadixNode* node, const string& word, int frequency) {
    int position = 0;

    // If the word is already in the list, raise its frequency and move it up.
    while (position < node->topKSize) {
        if (node->topK[position].word == word) {
            if (frequency > node->topK[position].frequency) {
                node->topK[position].frequency = frequency;

                while (position > 0 &&
                       node->topK[position].frequency >
                       node->topK[position - 1].frequency) {

                    Completion temp = node->topK[position];
                    node->topK[position] = node->topK[position - 1];
                    node->topK[position - 1] = temp;

                    position--;
                }
            }

            return;
        }

        position++;
    }

    // Otherwise find where it belongs.
    position = 0;

    while (position < node->topKSize &&
           node->topK[position].frequency >= frequency) {
        position++;
    }

    // Not in the top 5.
    if (position >= 5) {
        return;
    }

    if (node->topKSize < 5) {
        node->topKSize++;
    }

    // Shift lower words down one place (the last one falls off if full).
    for (int i = node->topKSize - 1; i > position; i--) {
        node->topK[i] = node->topK[i - 1];
    }

    node->topK[position].word = word;
    node->topK[position].frequency = frequency;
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

// Finds the prefix's node and copies its cached top 5 into results.
int RadixTrie::autocomplete(const string& prefix, Completion results[], int maxResults) const {
    if (maxResults <= 0) {
        return 0;
    }

    const RadixNode* node = findPrefixNode(prefix);

    if (node == nullptr) {
        return 0;
    }

    int count = node->topKSize;

    if (count > maxResults) {
        count = maxResults;
    }

    for (int i = 0; i < count; i++) {
        results[i] = node->topK[i];
    }

    return count;
}

void RadixTrie::remove(const string& word) {
    if (!isValidWord(word)) {
        return;
    }

    string path = "";
    removeHelper(root, word, 0, path);
}

// Goes down to the word's node, unmarks it, then on the way back up:
// - deletes a child that has no words left under it
// - merges a child into its only child if it is no longer a word end
// - fixes the top 5 of nodes that had the removed word in them
// Returns false if the word was not found.
bool RadixTrie::removeHelper(RadixNode* node, const string& word, int pos, string& path) {
    if (pos == (int)word.length()) {
        // Reached the node where the word ends.
        if (!node->isEndOfWord) {
            return false;
        }

        node->isEndOfWord = false;
        node->frequency = 0;
    }
    else {
        int index = getIndex(word[pos]);
        RadixNode* child = node->children[index];

        if (child == nullptr) {
            return false;
        }

        int matched = commonPrefixLength(word, pos, child->label);

        if (matched < (int)child->label.length()) {
            return false;
        }

        int oldLength = path.length();
        path += child->label;
        bool removed = removeHelper(child, word, pos + matched, path);
        path.erase(oldLength);

        if (!removed) {
            return false;
        }

        // Count the child's children and remember the last one found.
        int childCount = 0;
        int onlyChild = -1;

        for (int i = 0; i < 26; i++) {
            if (child->children[i] != nullptr) {
                childCount++;
                onlyChild = i;
            }
        }

        // No words left under the child: delete it.
        if (!child->isEndOfWord && childCount == 0) {
            delete child;
            node->children[index] = nullptr;
        }
        // Child is just a pass-through now: merge it into its only child.
        // Example: "r" with only child "t" becomes one node "rt".
        else if (!child->isEndOfWord && childCount == 1) {
            RadixNode* grandchild = child->children[onlyChild];
            grandchild->label = child->label + grandchild->label;
            node->children[index] = grandchild;
            delete child;
        }
    }

    if (topKContains(node, word)) {
        rebuildTopK(node, path);
    }

    return true;
}

bool RadixTrie::topKContains(const RadixNode* node, const string& word) const {
    for (int i = 0; i < node->topKSize; i++) {
        if (node->topK[i].word == word) {
            return true;
        }
    }

    return false;
}

// Puts all words under the node into a max-heap and takes the 5 biggest.
void RadixTrie::rebuildTopK(RadixNode* node, string& path) {
    Heap heap;
    collectWords(node, path, heap);

    node->topKSize = 0;

    while (!heap.isEmpty() && node->topKSize < 5) {
        HeapNode best = heap.extractMax();
        node->topK[node->topKSize].word = best.word;
        node->topK[node->topKSize].frequency = best.frequency;
        node->topKSize++;
    }
}

// path holds the letters from the root to node, so at a word end it is the word.
void RadixTrie::collectWords(const RadixNode* node, string& path, Heap& heap) const {
    if (node->isEndOfWord) {
        heap.insert(path, node->frequency);
    }

    for (int i = 0; i < 26; i++) {
        const RadixNode* child = node->children[i];

        if (child != nullptr) {
            int oldLength = path.length();
            path += child->label;
            collectWords(child, path, heap);
            path.erase(oldLength);
        }
    }
}

// Counts this node and all nodes under it.
int RadixTrie::countNodesHelper(const RadixNode* node) const {
    if (node == nullptr) {
        return 0;
    }

    int count = 1;

    for (int i = 0; i < 26; i++) {
        count += countNodesHelper(node->children[i]);
    }

    return count;
}

int RadixTrie::countNodes() const {
    return countNodesHelper(root);
}


// Same walk as findPrefixNode, but it saves the label of every node it visits.
int RadixTrie::getPath(const string& prefix, string labels[], int maxLabels) const {
    const RadixNode* current = root;
    int pos = 0;
    int count = 0;

    while (pos < (int)prefix.length()) {
        int index = getIndex(prefix[pos]);

        if (index == -1 || current->children[index] == nullptr) {
            return -1;
        }

        const RadixNode* child = current->children[index];
        int matched = commonPrefixLength(prefix, pos, child->label);

        if (count < maxLabels) {
            labels[count] = child->label;
        }
        count++;

        // Prefix used up, maybe in the middle of this label.
        if (pos + matched == (int)prefix.length()) {
            return count;
        }

        if (matched < (int)child->label.length()) {
            return -1;
        }

        pos += matched;
        current = child;
    }

    return count;
}

// Adds up the label lengths of this node and all nodes under it.
int RadixTrie::countLettersHelper(const RadixNode* node) const {
    if (node == nullptr) {
        return 0;
    }

    int letters = node->label.length();

    for (int i = 0; i < 26; i++) {
        letters += countLettersHelper(node->children[i]);
    }

    return letters;
}

int RadixTrie::countLabelLetters() const {
    return countLettersHelper(root);
}
