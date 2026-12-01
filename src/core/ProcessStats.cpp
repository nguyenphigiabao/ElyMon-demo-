#include "core/ProcessStats.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace elymon::proc {

Sample Read() {
    Sample s;
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS_EX mem{};
    mem.cb = sizeof(mem);
    HANDLE self = GetCurrentProcess();
    if (K32GetProcessMemoryInfo(self, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem), sizeof(mem))) {
        constexpr double kMB = 1024.0 * 1024.0;
        s.workingSetMB = static_cast<double>(mem.WorkingSetSize) / kMB;
        s.peakWorkingSetMB = static_cast<double>(mem.PeakWorkingSetSize) / kMB;
        s.privateMB = static_cast<double>(mem.PrivateUsage) / kMB;
        s.ok = true;
    }
    FILETIME created, exited, kernel, user;
    if (GetProcessTimes(self, &created, &exited, &kernel, &user)) {
        auto seconds = [](const FILETIME& t) {
            const unsigned long long v = (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
            return static_cast<double>(v) * 1e-7;  // 100 ns units
        };
        s.cpuSeconds = seconds(kernel) + seconds(user);
    }
#endif
    return s;
}

int LogicalCores() {
#if defined(_WIN32)
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return static_cast<int>(info.dwNumberOfProcessors);
#else
    return 1;
#endif
}

}  // namespace elymon::proc
