
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <conio.h>
#include "Trie.h"
#include "RadixTrie.h"
#include "PathView.h"
#include "HashTable.h"
#include "CircularQueue.h"
#include "FileParser.h"
#include "Heap.h"

using namespace std;

// Checks whether a frequency contains a valid positive integer.
bool parseFrequency(const string& token, int& frequency) {
    if (token.empty()) {
        return false;
    }

    int value = 0;

    for (int i = 0; i < (int)token.length(); i++) {
        if (token[i] < '0' || token[i] > '9') {
            return false;
        }

        int digit = token[i] - '0';

        if (value > (2147483647 - digit) / 10) {
            return false;
        }

        value = value * 10 + digit;
    }

    if (value <= 0) {
        return false;
    }

    frequency = value;
    return true;
}

// Loads the dictionary into the Hash Table.
bool loadHashTable(const string& filename, HashTable& table) {
    ifstream file(filename);

    if (!file.is_open()) {
        return false;
    }

    string line;

    while (getline(file, line)) {
        istringstream stream(line);

        string rawWord;
        string frequencyToken;

        if (!(stream >> rawWord)) {
            continue;
        }

        int frequency = 1;

        if (stream >> frequencyToken) {
            if (!parseFrequency(frequencyToken, frequency)) {
                continue;
            }

            string extra;

            if (stream >> extra) {
                continue;
            }
        }

        string word;

        if (normalizeWord(rawWord, word)) {
            table.insert(word, frequency);
        }
    }

    file.close();
    return true;
}

// Displays autocomplete suggestions.
void displayResults(Completion results[], int count) {
    if (count == 0) {
        cout << "No suggestions found.\n";
        return;
    }

    for (int i = 0; i < count; i++) {
        cout << i + 1 << ". "
             << results[i].word << " ("
             << results[i].frequency << ")\n";
    }
}


void displayFuzzyResults(FuzzyMatch results[], int count) {
    if (count == 0) {
        cout << "No close spelling matches found.\n";
        return;
    }

    cout << "\nDid you mean:\n";

    for (int i = 0; i < count; i++) {
        cout << i + 1 << ". "
             << results[i].word
             << " (Edit distance: "
             << results[i].editDistance
             << ", Frequency: "
             << results[i].frequency << ")\n";
    }
}


// Displays the recent search history.
void displayHistory(CircularQueue& history) {
    if (history.isEmpty()) {
        cout << "No recent searches.\n";
        return;
    }

    for (int i = 0; i < history.getSize(); i++) {
        string word;
        history.getFromNewest(i, word);

        cout << i + 1 << ". " << word << "\n";
    }
}

// Gets suggestions from whichever trie the user picked.
int getSuggestions(const Trie& trie, const RadixTrie& radix, bool useRadix,
                   const string& prefix, Completion results[]) {
    if (useRadix) {
        return rankedSearch(radix, prefix, results, 5);
    }

    return rankedSearch(trie, prefix, results, 5);
}

// Shows the nodes each trie walks through to reach the prefix.
void displayPaths(const Trie& trie, const RadixTrie& radix, bool useRadix, const string& prefix) {
    int standardNodes = 0;
    int radixNodes = 0;

    string standardPath = standardTriePath(trie, prefix, standardNodes);
    string radixPath = radixTriePath(radix, prefix, radixNodes);

    cout << "\nPath to \"" << prefix << "\":\n";
    cout << "Standard Trie (" << standardNodes << " nodes): " << standardPath
         << (useRadix ? "" : "   <- in use") << "\n";
    cout << "Radix Trie    (" << radixNodes << " nodes): " << radixPath
         << (useRadix ? "   <- in use" : "") << "\n";
}

// Asks the user which trie to use for autocomplete.
bool askUseRadix() {
    while (true) {
        cout << "\nWhich trie should power autocomplete?\n";
        cout << "1. Standard Trie\n";
        cout << "2. Radix Trie\n";
        cout << "Choice: ";

        string choice;
        getline(cin, choice);

        if (choice == "1") {
            return false;
        }

        if (choice == "2") {
            return true;
        }

        cout << "Please enter 1 or 2.\n";
    }
}

// Saves a search unless it is empty or repeats the newest one.
void recordSearch(CircularQueue& history, const string& search) {
    string newest;
    if (search.empty() || (history.rear(newest) && newest == search)) {
        return;
    }
    history.enqueue(search);
}

void testLiveInput(const Trie& trie, const RadixTrie& radix, bool useRadix, CircularQueue& history) {
    char prefix[100] = "";
    int length = 0;
    int cursor = -1;  // Offset from newest search while browsing history and -1 means not browsing.

    while (true) {
        // Clear the terminal and redraw the search.
        cout << "\033[2J\033[H";

        cout << "LIVE AUTOCOMPLETE (" << (useRadix ? "Radix Trie" : "Standard Trie") << ")\n";
        cout << "Type lowercase letters. Backspace deletes. Enter finishes.\n\n";

        cout << "Search: " << prefix << "\n\n";

        // Get suggestions from the chosen trie.
        if (length > 0) {
            Completion results[5];
            int count = getSuggestions(trie, radix, useRadix, prefix, results);

            cout << "Suggestions:\n";
            displayResults(results, count);

            displayPaths(trie, radix, useRadix, prefix);
        }

        int ch = _getch();

            if (ch == 13) {
            recordSearch(history, string(prefix));
            break;
        }

        // Arrow keys arrive as 0 or 224 followed by a key code: 72 = Up, 80 = Down.
        if (ch == 0 || ch == 224) {
            int key = _getch();
            string recalled;

            if (key == 72 && cursor + 1 < history.getSize()) {
                cursor++;
                history.getFromNewest(cursor, recalled);
            }
            else if (key == 80 && cursor >= 0) {
                cursor--;
                if (cursor >= 0) {
                    history.getFromNewest(cursor, recalled);
                }  // cursor == -1 leaves recalled empty (back to blank input)
            }
            else {
                continue;
            }

            // Replace the typed input with the recalled search.
            length = 0;
            while (length < (int)recalled.length() && length < 99) {
                prefix[length] = recalled[length];
                length++;
            }
            prefix[length] = '\0';
            continue;
        }

        // Backspace deletes the last character.
        if (ch == 8 || ch == 127) {
            if (length > 0) {
                length--;
                prefix[length] = '\0';
            }
        }
        // Accept lowercase English letters.
        else if (ch >= 'a' && ch <= 'z' && length < 99) {
            prefix[length] = (char)ch;
            length++;
            prefix[length] = '\0';
        }
    }

   
cout << "\033[2J\033[H";

cout << "Search finished. You typed: " << prefix << "\n";

if (length > 0) {

    bool found = useRadix ? radix.search(string(prefix)) : trie.search(string(prefix));

    if (found) {
        cout << "The word exists in the dictionary.\n";
    }
    else {
        int maxCandidates = 100;
        int maxResults = 5;

        FuzzyMatch candidates[100];
        FuzzyMatch results[5];

        int maxAllowed = getMaxEditDistance(length);

        int candidateCount = trie.getFuzzyMatches(
            string(prefix),
            candidates,
            maxCandidates,
            maxAllowed
        );

        int resultCount = rankFuzzyMatches(
            candidates,
            candidateCount,
            results,
            maxResults
        );

        displayFuzzyResults(results, resultCount);
    }
}
}




int main() {
    Trie trie;
    RadixTrie radix;
    HashTable table;
    CircularQueue history(5);

    string filename = "../data/dictionary.txt";
    int skipped = 0;

    int loaded = loadDictionary(filename, trie, skipped);

    if (loaded == -1) {
        cout << "Could not open dictionary file.\n";
        return 1;
    }

    // Both tries hold the same words so the user can switch at any time.
    if (loadDictionary(filename, radix, skipped) == -1) {
        cout << "Could not load Radix Trie.\n";
        return 1;
    }

    if (!loadHashTable(filename, table)) {
        cout << "Could not load Hash Table.\n";
        return 1;
    }

    cout << "Dictionary loaded successfully.\n";
    cout << "Loaded entries: " << loaded << "\n";
    cout << "Skipped lines: " << skipped << "\n";

    cout << nodeTotals(radix) << "\n";

    bool useRadix = askUseRadix();

    testLiveInput(trie, radix, useRadix, history);

    cout << "\nCommands:\n";
    cout << "Enter a prefix to search.\n";
    cout << ":lookup word\n";
    cout << ":add word frequency\n";
    cout << ":remove word\n";
    cout << ":history\n";
    cout << ":trie standard  or  :trie radix\n";
    cout << ":stats\n";
    cout << ":quit\n";
    cout << "Autocomplete is using the " << (useRadix ? "Radix Trie" : "Standard Trie") << ".\n";

    string input;

    while (true) {
        cout << "\n> ";
        getline(cin, input);

        if (input == ":quit") {
            break;
        }

        if (input.empty()) {
            continue;
        }

        if (input == ":history") {
            displayHistory(history);
            continue;
        }

        // Node count of both tries.
        if (input == ":stats") {
            cout << nodeTotals(radix) << "\n";
            continue;
        }

        // Switch which trie gives the suggestions.
        if (input == ":trie standard") {
            useRadix = false;
            cout << "Autocomplete is now using the Standard Trie.\n";
            continue;
        }

        if (input == ":trie radix") {
            useRadix = true;
            cout << "Autocomplete is now using the Radix Trie.\n";
            continue;
        }

        if (input.compare(0, 8, ":lookup ") == 0) {
            string rawWord = input.substr(8);
            string word;
            int frequency;

            if (normalizeWord(rawWord, word) &&
                table.search(word, frequency)) {
                cout << word << " has frequency "
                     << frequency << "\n";
            }
            else {
                cout << "Word not found.\n";
            }

            continue;
        }

        if (input.compare(0, 5, ":add ") == 0) {
            istringstream stream(input.substr(5));

            string rawWord;
            string frequencyToken;
            string extra;
            string word;
            int frequency;

            if (stream >> rawWord >> frequencyToken &&
                !(stream >> extra) &&
                normalizeWord(rawWord, word) &&
                parseFrequency(frequencyToken, frequency)) {

                trie.insert(word, frequency);
                radix.insert(word, frequency);
                table.insert(word, frequency);

                cout << "Word added successfully.\n";
            }
            else {
                cout << "Invalid input. Use: :add word frequency\n";
            }

            continue;
        }

        if (input.compare(0, 8, ":remove ") == 0) {
            string rawWord = input.substr(8);
            string word;

            if (normalizeWord(rawWord, word) &&
                trie.search(word)) {

                trie.remove(word);
                radix.remove(word);
                table.remove(word);

                cout << "Word removed successfully.\n";
            }
            else {
                cout << "Word not found.\n";
            }

            continue;
        }

        string prefix;

        if (!normalizeWord(input, prefix)) {
            cout << "Invalid prefix.\n";
            continue;
        }

        
recordSearch(history, prefix);

Completion results[5];
int count = getSuggestions(trie, radix, useRadix, prefix, results);

if (count > 0) {
    displayResults(results, count);
    displayPaths(trie, radix, useRadix, prefix);
}
else {
    cout << "No autocomplete suggestions found.\n";

    FuzzyMatch candidates[100];
    FuzzyMatch fuzzyResults[5];

    int maxAllowed = getMaxEditDistance((int)prefix.length());

    int candidateCount = trie.getFuzzyMatches(
        prefix,
        candidates,
        100,
        maxAllowed
    );

    int resultCount = rankFuzzyMatches(
        candidates,
        candidateCount,
        fuzzyResults,
        5
    );

    displayFuzzyResults(fuzzyResults, resultCount);
}

    }

    cout << "Program terminated.\n";

    return 0;
}
