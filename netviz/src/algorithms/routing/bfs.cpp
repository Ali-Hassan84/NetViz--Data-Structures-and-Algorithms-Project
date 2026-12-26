#include "routing.h"
#include "data_structures/queue.h"
#include <algorithm>

KHopResult BfsKHop(const Graph& g, const Node* start, int k, Direction dir) {
    KHopResult result;
    int nodeCount = g.nodes.size;
    if (start == nullptr || nodeCount == 0) return result;

    int* hop = static_cast<int*>(std::malloc(sizeof(int) * nodeCount));
    for (int i = 0; i < nodeCount; ++i) hop[i] = -1;

    IntQueue queue;
    IntQueueInit(queue, nodeCount);

    hop[start->index] = 0;
    IntQueuePush(queue, start->index);

    while (!IntQueueEmpty(queue)) {
        int currentIndex = IntQueuePop(queue);
        const Node* current = g.nodes.data[currentIndex];
        int currentHop = hop[currentIndex];

        // keep the boundary nodes in the result without expanding them
        if (k >= 0 && currentHop >= k) continue;

        int nextHop = currentHop + 1;

        VisitNeighbors(*current, dir, [&](Node* next) {
            if (hop[next->index] >= 0) return;
            hop[next->index] = nextHop;
            IntQueuePush(queue, next->index);
        });
    }

    // popping leaves the discovery order in the queue buffer
    result.count = queue.tail;
    result.nodes = static_cast<int*>(std::malloc(sizeof(int) * result.count));
    result.hops = static_cast<int*>(std::malloc(sizeof(int) * result.count));

    for (int i = 0; i < result.count; ++i) {
        int nodeIndex = queue.data[i];
        result.nodes[i] = nodeIndex;
        result.hops[i] = hop[nodeIndex];
        if (result.hops[i] > result.maxHop) result.maxHop = result.hops[i];
    }

    IntQueueFree(queue);
    std::free(hop);
    return result;
}

void KHopFree(KHopResult& r) {
    std::free(r.nodes);
    std::free(r.hops);
    r = KHopResult();
}

PathResult FewestHops(const Graph& g, const Node* src, const Node* dst) {
    PathResult result;
    if (!src || !dst) return result;
    int n = g.nodes.size;
    int* previous = new int[n];
    std::fill_n(previous, n, -1);
    IntQueue queue;
    IntQueueInit(queue, n);
    // mark the source visited until we trace the path back
    previous[src->index] = src->index;
    IntQueuePush(queue, src->index);
    while (!IntQueueEmpty(queue)) {
        int u = IntQueuePop(queue);
        ++result.settled;
        if (u == dst->index) break;
        const auto& out = g.nodes.data[u]->out;
        for (int i = 0; i < out.size; ++i) {
            int v = out.data[i].to->index;
            if (previous[v] >= 0) continue;
            previous[v] = u;
            IntQueuePush(queue, v);
        }
    }
    if (previous[dst->index] >= 0) {
        previous[src->index] = -1;
        result.found = true;
        result.nodes = CopyPathFromPrevious(previous, dst->index, &result.length);
        for (int i = 1; i < result.length; ++i) {
            const Node* from = g.nodes.data[result.nodes[i - 1]];
            const Node* to = g.nodes.data[result.nodes[i]];
            result.totalWeight += NodeFindArc(from, to)->weight;
        }
    }
    delete[] previous;
    IntQueueFree(queue);
    return result;
}
