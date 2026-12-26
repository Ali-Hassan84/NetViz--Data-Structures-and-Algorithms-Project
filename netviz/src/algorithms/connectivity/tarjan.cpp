#include "connectivity.h"
#include <algorithm>

Cuts Tarjan(const Graph& g) {
    struct Visit {
        int time = 0, low = 0, parent = -1;
        int next = 0, children = 0;
        bool cut = false;
    };
    Cuts cuts;
    auto visits = new Visit[g.nodes.size];
    int clock = 0;
    // the parent chain doubles as a dfs stack, even for very long paths
    for (int root = 0; root < g.nodes.size; ++root) {
        if (visits[root].time) continue;
        int u = root;
        while (u >= 0) {
            Visit& here = visits[u];
            if (!here.time) here.low = here.time = ++clock;
            const Node& node = *g.nodes.data[u];
            if (here.next < node.out.size + node.in.size) {
                int j = here.next++;
                int v =
                    j < node.out.size ? node.out.data[j].to->index : node.in.data[j - node.out.size]->index;
                if (v == here.parent) continue;
                if (!visits[v].time) {
                    ++here.children;
                    visits[v].parent = u;
                    u = v;
                } else {
                    here.low = std::min(here.low, visits[v].time);
                }
                continue;
            }

            // a back edge to the parent saves this link, but may leave the parent critical
            int p = here.parent;
            if (p < 0) {
                here.cut = here.children > 1;
            } else {
                Visit& parent = visits[p];
                parent.low = std::min(parent.low, here.low);
                if (parent.parent >= 0 && here.low >= parent.time) parent.cut = true;
                if (here.low > parent.time) DynArrayPush(cuts.bridges, Bridge{p, u});
            }
            if (here.cut) DynArrayPush(cuts.hubs, u);
            u = p;
        }
    }
    delete[] visits;
    return cuts;
}

void CutsFree(Cuts& cuts) {
    DynArrayFree(cuts.hubs);
    DynArrayFree(cuts.bridges);
}
