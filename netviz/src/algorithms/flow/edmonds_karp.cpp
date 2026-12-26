#include "flow.h"
#include "data_structures/queue.h"
#include <algorithm>
#include <climits>

namespace {
struct Residual {
    int to, reverse, remaining;
};

struct Step {
    int from, slot;
};
}

FlowResult EdmondsKarp(const Graph& g, const Node* source, const Node* target) {
    FlowResult result;
    if (!source || !target || source == target) return result;
    const int n = g.nodes.size, s = source->index, t = target->index;
    auto adj = new DynArray<Residual>[n];
    DynArray<int> forwardSlots;
    // keep a separate reverse slot for each arc, even when the opposite arc exists
    for (int u = 0; u < n; ++u) {
        const auto& out = g.nodes.data[u]->out;
        for (int i = 0; i < out.size; ++i) {
            const Edge& edge = out.data[i];
            int v = edge.to->index;
            int slot = adj[u].size;
            DynArrayPush(adj[u], Residual{v, adj[v].size, edge.capacityMbps});
            DynArrayPush(adj[v], Residual{u, slot, 0});
            DynArrayPush(forwardSlots, slot);
            DynArrayPush(result.arcs, FlowArc{u, v, edge.capacityMbps, 0, false});
        }
    }

    Step* path = new Step[n];
    bool* seen = result.sourceSide = new bool[n];
    IntQueue q;
    IntQueueInit(q, n);
    while (true) {
        q.head = q.tail = 0;
        std::fill_n(seen, n, false);
        seen[s] = true;
        IntQueuePush(q, s);
        while (!IntQueueEmpty(q) && !seen[t]) {
            int u = IntQueuePop(q);
            for (int j = 0; j < adj[u].size; ++j) {
                const Residual& edge = adj[u].data[j];
                if (edge.remaining == 0 || seen[edge.to]) continue;
                seen[edge.to] = true;
                path[edge.to] = {u, j};
                IntQueuePush(q, edge.to);
            }
        }
        if (!seen[t]) break;

        // send as much as the narrowest residual arc allows
        int amount = INT_MAX;
        for (int v = t; v != s; v = path[v].from) {
            Step step = path[v];
            amount = std::min(amount, adj[step.from].data[step.slot].remaining);
        }
        for (int v = t; v != s; v = path[v].from) {
            Step step = path[v];
            Residual& edge = adj[step.from].data[step.slot];
            edge.remaining -= amount;
            adj[v].data[edge.reverse].remaining += amount;
        }
        result.total += amount;
        ++result.augmentations;
    }

    // the final unsuccessful bfs leaves the source side of a minimum cut
    for (int i = 0; i < result.arcs.size; ++i) {
        FlowArc& arc = result.arcs.data[i];
        int slot = forwardSlots.data[i];
        arc.used = arc.capacity - adj[arc.from].data[slot].remaining;
    }
    FindMinimumCut(result);
    DynArrayFree(forwardSlots);
    IntQueueFree(q);
    delete[] path;
    for (int i = 0; i < n; ++i) DynArrayFree(adj[i]);
    delete[] adj;
    return result;
}

void FlowFree(FlowResult& flow) {
    delete[] flow.sourceSide;
    DynArrayFree(flow.arcs);
    DynArrayFree(flow.cut);
    flow = {};
}
