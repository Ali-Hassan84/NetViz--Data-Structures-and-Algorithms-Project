#include "connectivity.h"
#include <algorithm>

StrongGroups Kosaraju(const Graph& g) {
    StrongGroups result;
    const int n = g.nodes.size;
    result.group = new int[n];
    std::fill_n(result.group, n, -1);
    int* next = new int[n]();
    int* stack = new int[n];
    int* order = new int[n];
    int done = 0, top = 0;
    // record a vertex only after finishing all its descendants
    for (int root = 0; root < n; ++root) {
        if (result.group[root] != -1) continue;
        stack[top++] = root;
        result.group[root] = -2;
        while (top) {
            int u = stack[top - 1];
            const auto& out = g.nodes.data[u]->out;
            if (next[u] == out.size) {
                order[done++] = u;
                --top;
                continue;
            }
            int v = out.data[next[u]++].to->index;
            if (result.group[v] != -1) continue;
            result.group[v] = -2;
            stack[top++] = v;
        }
    }
    // incoming neighbours already give us the transpose
    while (done) {
        int root = order[--done];
        if (result.group[root] >= 0) continue;
        int id = result.sizes.size, size = 0;
        result.group[root] = id;
        stack[top++] = root;
        while (top) {
            int u = stack[--top];
            ++size;
            const auto& in = g.nodes.data[u]->in;
            for (int j = 0; j < in.size; ++j) {
                int v = in.data[j]->index;
                if (result.group[v] >= 0) continue;
                result.group[v] = id;
                stack[top++] = v;
            }
        }
        DynArrayPush(result.sizes, size);
        result.largest = std::max(result.largest, size);
    }
    delete[] order;
    delete[] stack;
    delete[] next;
    return result;
}

void GroupsFree(StrongGroups& groups) {
    delete[] groups.group;
    DynArrayFree(groups.sizes);
    groups = {};
}
