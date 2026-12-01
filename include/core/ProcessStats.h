#pragma once

// Process-level measurements for the development benchmark (--bench-*). Windows only; on other
// platforms every value stays 0 and `ok` is false. Kept apart from raylib (windows.h clashes).
namespace elymon::proc {

struct Sample {
    bool ok = false;
    double workingSetMB = 0.0;      // physical RAM in use now
    double peakWorkingSetMB = 0.0;  // highest working set since start
    double privateMB = 0.0;         // committed private memory (heap, driver buffers)
    double cpuSeconds = 0.0;        // user + kernel time of the whole process
};

Sample Read();
int LogicalCores();

}  // namespace elymon::proc
