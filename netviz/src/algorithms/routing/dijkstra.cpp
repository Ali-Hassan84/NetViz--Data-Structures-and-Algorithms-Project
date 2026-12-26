#include "weighted_search.h"
#include "data_structures/min_heap.h"
#include <limits>

PathResult DijkstraShortestPath(const Graph& g, const Node* src, const Node* dst) {
    // a zero estimate orders the heap by cost so far
    return SearchPath(g, src, dst, 0);
}

// yen can exclude part of an earlier route without editing the graph
PathResult SearchPath(const Graph& g, const Node* src, const Node* dst, double scale, const bool* blocked,
                      const bool* blockedExit) {
    PathResult result;
    int nodeCount = g.nodes.size;
    if (src == nullptr || dst == nullptr || nodeCount == 0) return result;

    double* dist = static_cast<double*>(std::malloc(sizeof(double) * nodeCount));
    int* previous = static_cast<int*>(std::malloc(sizeof(int) * nodeCount));
    char* settled = static_cast<char*>(std::calloc(nodeCount, 1));

    for (int i = 0; i < nodeCount; ++i) {
        dist[i] = std::numeric_limits<double>::infinity();
        previous[i] = -1;
    }

    // the heap can hold several offers for a vertex until the cheapest one is settled
    MinHeap heap;
    dist[src->index] = 0.0;
    MinHeapPush(heap, 0.0, src->index);

    while (!MinHeapEmpty(heap)) {
        HeapItem smallest = MinHeapPop(heap);
        int currentIndex = smallest.value;

        // ignore older heap entries after a cheaper route wins
        if (settled[currentIndex]) continue;

        settled[currentIndex] = 1;
        result.settled++;

        if (currentIndex == dst->index) break;

        const Node* current = g.nodes.data[currentIndex];

        for (int i = 0; i < current->out.size; ++i) {
            const Edge& edge = current->out.data[i];
            int nextIndex = edge.to->index;

            if (settled[nextIndex] || (blocked && blocked[nextIndex])) continue;
            if (current == src && blockedExit && blockedExit[nextIndex]) continue;

            double newDistance = dist[currentIndex] + edge.weight;
            if (newDistance < dist[nextIndex]) {
                dist[nextIndex] = newDistance;
                previous[nextIndex] = currentIndex;
                double estimate = scale > 0 ? scale * RouteDistance(g, edge.to, dst) : 0;
                MinHeapPush(heap, newDistance + estimate, nextIndex);
            }
        }
    }

    if (settled[dst->index]) {
        result.found = true;
        result.totalWeight = dist[dst->index];
        result.nodes = CopyPathFromPrevious(previous, dst->index, &result.length);
    }

    MinHeapFree(heap);
    std::free(dist);
    std::free(previous);
    std::free(settled);
    return result;
}
