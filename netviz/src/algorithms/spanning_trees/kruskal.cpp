#include "forest.h"
#include "data_structures/disjoint_set.h"
#include "data_structures/min_heap.h"

Forest Kruskal(const Graph& g) {
    Forest forest;
    forest.trees = g.nodes.size;
    auto sets = new DisjointSet[g.nodes.size];
    DynArray<Link> edges;
    MinHeap order;
    for (int u = 0; u < g.nodes.size; ++u) {
        sets[u].parent = u;
        const auto& out = g.nodes.data[u]->out;
        for (int j = 0; j < out.size; ++j) {
            const Edge& e = out.data[j];
            if (!e.undirectedLink || u >= e.to->index) continue;
            MinHeapPush(order, e.weight, edges.size);
            DynArrayPush(edges, Link{u, e.to->index, e.weight});
        }
    }

    // each pop gives the cheapest remaining link across the entire graph
    while (!MinHeapEmpty(order) && forest.trees > 1) {
        Link e = edges.data[MinHeapPop(order).value];
        if (UnionSets(sets, e.from, e.to)) AddLink(forest, e);
    }
    delete[] sets;
    MinHeapFree(order);
    DynArrayFree(edges);
    return forest;
}
