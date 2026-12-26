#pragma once
#include <cmath>
#include <cstdio>

inline int g_checks = 0, g_failed = 0;
#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        ++g_checks;                                                                                          \
        if (!(cond)) {                                                                                       \
            ++g_failed;                                                                                      \
            std::printf("  FAIL %s line %d: %s\n", __FILE__, __LINE__, #cond);                               \
        }                                                                                                    \
    } while (0)
#define SECTION(name) std::printf("[test] %s\n", name)

inline bool Near(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) < eps;
}
