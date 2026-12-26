#include "routing.h"
#include "data_structures/min_heap.h"
#include <algorithm>
#include <climits>

PathResult WidestPath(const Graph& g, const Node* source, const Node* target) {
    PathResult result;
    if (!source || !target || source == target) return result;
    const int n = g.nodes.size, s = source->index, t = target->index;
    auto width = new int[n]();
    auto parent = new int[n];
    MinHeap heap;
    width[s] = INT_MAX;
    parent[s] = -1;
    // negative priorities let the existing heap return the widest route first
    MinHeapPush(heap, -width[s], s);
    while (!MinHeapEmpty(heap)) {
        HeapItem item = MinHeapPop(heap);
        int u = item.value;
        if (-item.key != width[u]) continue;
        ++result.settled;
        if (u == t) break;
        const auto& out = g.nodes.data[u]->out;
        for (int j = 0; j < out.size; ++j) {
            const Edge& e = out.data[j];
            int v = e.to->index;
            int candidate = std::min(width[u], e.capacityMbps);
            if (candidate <= width[v]) continue;
            width[v] = candidate;
            parent[v] = u;
            MinHeapPush(heap, -candidate, v);
        }
    }
    if (width[t]) {
        result.found = true;
        result.totalWeight = width[t];
        result.nodes = CopyPathFromPrevious(parent, t, &result.length);
    }
    MinHeapFree(heap);
    delete[] parent;
    delete[] width;
    return result;
}
