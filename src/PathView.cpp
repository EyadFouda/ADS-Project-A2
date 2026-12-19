#include "PathView.h"

// The standard trie has one node per letter, so the path is just the letters.
string standardTriePath(const Trie& trie, const string& prefix, int& nodesVisited) {
    nodesVisited = 0;

    if (!trie.startsWith(prefix)) {
        return "no word starts with this";
    }

    string text = "root";

    for (int i = 0; i < (int)prefix.length(); i++) {
        text += " -> ";
        text += prefix[i];
    }

    nodesVisited = prefix.length();
    return text;
}

// The radix trie can hold several letters per node, so we ask it for its labels.
string radixTriePath(const RadixTrie& radix, const string& prefix, int& nodesVisited) {
    const int MAX_LABELS = 100;
    string labels[MAX_LABELS];

    nodesVisited = radix.getPath(prefix, labels, MAX_LABELS);

    if (nodesVisited == -1) {
        nodesVisited = 0;
        return "no word starts with this";
    }

    string text = "root";

    for (int i = 0; i < nodesVisited && i < MAX_LABELS; i++) {
        text += " -> \"" + labels[i] + "\"";
    }

    return text;
}

// Adds commas: 107757 -> "107,757"
static string withCommas(int number) {
    string digits = to_string(number);
    string text = "";

    for (int i = 0; i < (int)digits.length(); i++) {
        if (i > 0 && (digits.length() - i) % 3 == 0) {
            text += ',';
        }
        text += digits[i];
    }

    return text;
}

// Both tries hold the same words. A standard trie uses one node per letter,
// so its node count is the root plus every letter stored in the radix labels.
string nodeTotals(const RadixTrie& radix) {
    int radixNodes = radix.countNodes();
    int standardNodes = radix.countLabelLetters() + 1;
    int percentFewer = 100 - (radixNodes * 100) / standardNodes;

    return "Standard Trie: " + withCommas(standardNodes) + " nodes | Radix Trie: "
           + withCommas(radixNodes) + " nodes (" + to_string(percentFewer) + "% fewer)";
}
