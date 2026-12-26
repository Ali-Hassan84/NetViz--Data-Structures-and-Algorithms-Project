#include "app_state.h"
#include <cstdio>

static void AfterOutage(AppState& s, const std::string& name) {
    int before = s.comps.count;
    double oldCost = s.path.totalWeight;
    long long oldFlow = s.flow.total;
    bool routed = s.path.found && s.a && s.b;
    ++s.changes;
    s.m.hasLookup = false;
    s.colorByComponent = true;
    RefreshGraph(s);
    char route[80] = {};
    if (s.mode == Mode::Flow && s.a && s.b)
        std::snprintf(route, sizeof(route), "    Flow %lld to %lld Mbps", oldFlow, s.flow.total);
    else if (routed && s.path.found)
        std::snprintf(route, sizeof(route), "    Best route %.5g to %.5g ms", oldCost, s.path.totalWeight);
    else if (routed)
        std::snprintf(route, sizeof(route), "    Route unavailable");
    AppSetStatus(s, "%.34s offline    Components %d to %d%s    R to restore", name.c_str(), before,
                 s.comps.count, route);
}

void AppSimulateCut(AppState& s) {
    if (s.mode != Mode::Flow || !s.flow.cut.size) return;
    // take each cut link offline, then recompute the network once
    for (int i = 0; i < s.flow.cut.size; ++i) {
        const FlowArc& edge = s.flow.arcs.data[s.flow.cut.data[i]];
        GraphRemoveEdge(s.graph, s.graph.nodes.data[edge.from]->id, s.graph.nodes.data[edge.to]->id);
    }
    AfterOutage(s, "Minimum cut links");
}

void AppDisableNode(AppState& s, Node* node) {
    if (!node) return;
    std::string id = node->id;
    if (node == s.a) s.a = s.b = nullptr;
    if (node == s.b) s.b = nullptr;
    if (GraphRemoveNode(s.graph, id)) AfterOutage(s, id);
}

void AppDeleteSelected(AppState& s) {
    AppDisableNode(s, s.a);
}

void AppCutLink(AppState& s) {
    if (!s.a || !s.b) {
        AppSetStatus(s, "Select both ends of a link first");
        return;
    }
    const auto& a = s.a->id;
    const auto& b = s.b->id;
    bool removed = GraphRemoveEdge(s.graph, a, b);
    if (GraphRemoveEdge(s.graph, b, a)) removed = true;
    if (removed)
        AfterOutage(s, a + " / " + b);
    else
        AppSetStatus(s, "There is no direct link between these nodes");
}
