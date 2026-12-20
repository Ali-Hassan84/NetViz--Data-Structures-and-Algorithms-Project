// timer.h - monotonic nanosecond clock for live metrics and benchmarks.
#pragma once

#include <chrono>

// Current time in nanoseconds. Only differences between two readings matter.
inline double NowNs() {
    using namespace std::chrono;
    std::chrono::steady_clock::duration now = steady_clock::now().time_since_epoch();
    return static_cast<double>(duration_cast<nanoseconds>(now).count());
}
