#ifndef PATHVIEW_H
#define PATHVIEW_H

#include <string>
#include "Trie.h"
#include "RadixTrie.h"

using namespace std;

// Shows how each trie reaches a prefix, so the difference can be seen in the demo.

// Example for "tea": root -> t -> e -> a   (nodesVisited = 3)
string standardTriePath(const Trie& trie, const string& prefix, int& nodesVisited);

// Example for "tea": root -> "te" -> "am"   (nodesVisited = 2)
string radixTriePath(const RadixTrie& radix, const string& prefix, int& nodesVisited);

// Example: Standard Trie: 107,757 nodes | Radix Trie: 55,544 nodes (48% fewer)
string nodeTotals(const RadixTrie& radix);

#endif
