#include "forest.h"
#include "data_structures/min_heap.h"
#include <limits>

Forest Prim(const Graph& g, int start) {
    struct Candidate {
        double cost = std::numeric_limits<double>::infinity();
        int from = -1;
        bool used = false;
    };
    int n = g.nodes.size;
    if (start < 0 || start >= n) start = 0;
    Forest forest;
    forest.trees = n;
    auto best = new Candidate[n];
    MinHeap heap;
    // restart for islands that the chosen seed cannot reach
    for (int i = 0; i < n; ++i) {
        int seed = (start + i) % n;
        if (best[seed].used) continue;
        MinHeapPush(heap, 0, seed);
        while (!MinHeapEmpty(heap)) {
            int u = MinHeapPop(heap).value;
            if (best[u].used) continue;
            best[u].used = true;
            if (best[u].from >= 0) AddLink(forest, {best[u].from, u, best[u].cost});

            const auto& out = g.nodes.data[u]->out;
            for (int j = 0; j < out.size; ++j) {
                const Edge& e = out.data[j];
                int v = e.to->index;
                if (!e.undirectedLink || best[v].used || e.weight >= best[v].cost) continue;
                best[v].cost = e.weight;
                best[v].from = u;
                MinHeapPush(heap, e.weight, v);
            }
        }
    }
    delete[] best;
    MinHeapFree(heap);
    return forest;
}
