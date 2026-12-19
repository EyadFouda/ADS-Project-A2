// windows.h is included first and this file has no "using namespace std",
// because windows.h defines a type called byte that clashes with std::byte.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif

#include "MemoryStats.h"

long long getProcessMemoryBytes() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX info;

    if (GetProcessMemoryInfo(GetCurrentProcess(),
                             (PROCESS_MEMORY_COUNTERS*)&info,
                             sizeof(info))) {
        return (long long)info.PrivateUsage;  // memory this program has allocated
    }
#endif

    return -1;
}
