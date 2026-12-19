#ifndef MEMORYSTATS_H
#define MEMORYSTATS_H

#include <string>

// Bytes a string uses on the heap.
// Short strings are stored inside the string object, so they use 0.
inline long long stringHeapBytes(const std::string& text) {
    const char* buffer = text.data();
    const char* start = reinterpret_cast<const char*>(&text);
    const char* end = start + sizeof(std::string);

    if (buffer >= start && buffer < end) {
        return 0;
    }

    return (long long)text.capacity() + 1;  // +1 for '\0'
}

// Memory the whole program is using right now, as reported by Windows.
// Returns -1 if it cannot be read.
long long getProcessMemoryBytes();

#endif
