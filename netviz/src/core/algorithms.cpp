#include "algorithms.h"
#include <cfloat>
#include "int_queue.h"
#include "min_heap.h"

// =============================================================================
// BFS limited to k hops
// =============================================================================
//
// hop[i] = shortest number of edges from the start node to node i.
//         -1 means "not reached yet".
//
// The queue is a simple array. Because every node is added at most once,
// its capacity only needs to be the total number of nodes.
//
// A node is only expanded while its hop count is less than k. This stops the
// search after k layers. A negative k means "no limit".

KHopResult BfsKHop(const Graph& g, const Node* start, int k, Direction dir) {
    KHopResult result;
    int nodeCount = g.nodes.size;
    if (start == nullptr || nodeCount == 0) return result;

    int* hop = static_cast<int*>(std::malloc(sizeof(int) * nodeCount));
    for (int i = 0; i < nodeCount; ++i) hop[i] = -1;

    IntQueue queue;
    IntQueueInit(queue, nodeCount);

    // The start node is at distance 0 from itself.
    hop[start->index] = 0;
    IntQueuePush(queue, start->index);

    while (!IntQueueEmpty(queue)) {
        int currentIndex = IntQueuePop(queue);
        const Node* current = g.nodes.data[currentIndex];
        int currentHop = hop[currentIndex];

        // We reached the hop limit, so do not add another layer.
        if (k >= 0 && currentHop >= k) continue;

        int nextHop = currentHop + 1;

        // Follow arcs leaving "current".
        if (dir != DIR_IN) {
            for (int i = 0; i < current->out.size; ++i) {
                int neighborIndex = current->out.data[i].to->index;
                if (hop[neighborIndex] == -1) {
                    hop[neighborIndex] = nextHop;
                    IntQueuePush(queue, neighborIndex);
                }
            }
        }

        // Follow arcs entering "current".
        if (dir != DIR_OUT) {
            for (int i = 0; i < current->in.size; ++i) {
                int neighborIndex = current->in.data[i]->index;
                if (hop[neighborIndex] == -1) {
                    hop[neighborIndex] = nextHop;
                    IntQueuePush(queue, neighborIndex);
                }
            }
        }
    }

    // Every node pushed into the queue is part of the result, in BFS order.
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

// =============================================================================
// Dijkstra's shortest path
// =============================================================================
//
// dist[i]     = best known total latency from src to node i
// previous[i] = node just before i on that best route (-1 for none)
// settled[i]  = 1 once node i has the final shortest distance
//
// The min-heap stores (distance, node). When a shorter route to a node is
// found, a new heap entry is added. The older, longer entry is left in the
// heap and ignored when it eventually pops out ("lazy deletion").

static int* CopyPathFromPrevious(const int* previous, int target, int* outLength) {
    // First count how many nodes are on the path.
    int length = 1;
    for (int at = target; previous[at] != -1; at = previous[at]) {
        ++length;
    }

    // Build the path backwards, starting from the target.
    int* path = static_cast<int*>(std::malloc(sizeof(int) * length));
    int position = length - 1;
    for (int at = target; at != -1; at = previous[at]) {
        path[position] = at;
        position--;
    }

    *outLength = length;
    return path;
}

PathResult DijkstraShortestPath(const Graph& g, const Node* src, const Node* dst) {
    PathResult result;
    int nodeCount = g.nodes.size;
    if (src == nullptr || dst == nullptr || nodeCount == 0) return result;

    double* dist = static_cast<double*>(std::malloc(sizeof(double) * nodeCount));
    int* previous = static_cast<int*>(std::malloc(sizeof(int) * nodeCount));
    char* settled = static_cast<char*>(std::calloc(nodeCount, 1));

    for (int i = 0; i < nodeCount; ++i) {
        dist[i] = DBL_MAX;                    // no route found yet
        previous[i] = -1;
    }

    MinHeap heap;
    dist[src->index] = 0.0;
    MinHeapPush(heap, 0.0, src->index);

    while (!MinHeapEmpty(heap)) {
        HeapItem smallest = MinHeapPop(heap);
        int currentIndex = smallest.value;

        // An old heap entry for a node that is already settled is stale.
        if (settled[currentIndex]) continue;

        settled[currentIndex] = 1;
        result.settled++;

        // Once the target is settled, its distance cannot improve.
        if (currentIndex == dst->index) break;

        const Node* current = g.nodes.data[currentIndex];

        for (int i = 0; i < current->out.size; ++i) {
            const Edge& edge = current->out.data[i];
            int nextIndex = edge.to->index;

            if (settled[nextIndex]) continue;

            double newDistance = dist[currentIndex] + edge.weight;
            if (newDistance < dist[nextIndex]) {
                dist[nextIndex] = newDistance;
                previous[nextIndex] = currentIndex;
                MinHeapPush(heap, newDistance, nextIndex);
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

void PathFree(PathResult& p) {
    std::free(p.nodes);
    p = PathResult();
}

// =============================================================================
// Weakly connected components
// =============================================================================
//
// Two nodes are in the same component if a path exists between them when arc
// direction is ignored. That is why this BFS follows both out-arcs and in-arcs.

ComponentInfo LabelComponents(Graph& g) {
    ComponentInfo info;
    int nodeCount = g.nodes.size;

    for (int i = 0; i < nodeCount; ++i) {
        g.nodes.data[i]->component = -1;
    }
    if (nodeCount == 0) return info;

    IntQueue queue;
    IntQueueInit(queue, nodeCount);

    for (int startIndex = 0; startIndex < nodeCount; ++startIndex) {
        if (g.nodes.data[startIndex]->component >= 0) continue;

        int componentId = info.count;
        info.count++;
        int componentSize = 0;

        // Reuse the same queue array for each component by resetting the ends.
        queue.head = 0;
        queue.tail = 0;

        g.nodes.data[startIndex]->component = componentId;
        IntQueuePush(queue, startIndex);

        while (!IntQueueEmpty(queue)) {
            int currentIndex = IntQueuePop(queue);
            const Node* current = g.nodes.data[currentIndex];
            componentSize++;

            // Follow outgoing arcs.
            for (int i = 0; i < current->out.size; ++i) {
                Node* next = current->out.data[i].to;
                if (next->component < 0) {
                    next->component = componentId;
                    IntQueuePush(queue, next->index);
                }
            }

            // Follow incoming arcs as well, so direction does not matter.
            for (int i = 0; i < current->in.size; ++i) {
                Node* next = current->in.data[i];
                if (next->component < 0) {
                    next->component = componentId;
                    IntQueuePush(queue, next->index);
                }
            }
        }

        DynArrayPush(info.sizes, componentSize);
        if (componentSize > info.largest) info.largest = componentSize;
    }

    IntQueueFree(queue);
    return info;
}

void ComponentInfoFree(ComponentInfo& c) {
    DynArrayFree(c.sizes);
    c.count = 0;
    c.largest = 0;
}
