#pragma once
#include <cstdlib>

struct PathResult {
    bool found = false;
    int* nodes = nullptr;
    int length = 0;
    double totalWeight = 0.0;
    int settled = 0;
};

inline int* CopyPathFromPrevious(const int* previous, int target, int* outLength) {
    int length = 1;
    for (int at = target; previous[at] != -1; at = previous[at]) {
        ++length;
    }

    int* path = static_cast<int*>(std::malloc(sizeof(int) * length));
    int position = length - 1;
    for (int at = target; at != -1; at = previous[at]) {
        path[position] = at;
        position--;
    }

    *outLength = length;
    return path;
}

inline void PathFree(PathResult& p) {
    std::free(p.nodes);
    p = PathResult();
}
