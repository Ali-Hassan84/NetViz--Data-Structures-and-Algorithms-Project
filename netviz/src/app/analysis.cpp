#include "app_state.h"
#include "utilities/timer.h"
#include <algorithm>

void FreeAnalysis(AppState& s) {
    ForestFree(s.forest);
    CutsFree(s.cuts);
    GroupsFree(s.groups);
    FlowFree(s.flow);
    PathFree(s.widest);
    AlternativesFree(s.alternatives);
}

const PathResult& ActivePath(const AppState& s) {
    if (s.mode == Mode::Yen && s.alternatives.paths.size) return s.alternatives.paths.data[s.rank];
    if (s.mode == Mode::Flow) return s.widest;
    if (s.route == Route::BFS) return s.fewest;
    if (s.route == Route::AStar) return s.astar;
    return s.path;
}

int VisibleLinks(const AppState& s) {
    int count = s.forest.links.size;
    if (count > 100) return count;
    return std::clamp(1 + int((s.now - s.started) * 7), 0, count);
}

void AppSetMode(AppState& s, Mode mode) {
    s.mode = mode;
    s.cutPage = s.rank = 0;
    if (mode != Mode::Flow) s.showWidest = false;
    FreeAnalysis(s);
    double start = NowNs();
    if (mode == Mode::Kruskal) s.forest = Kruskal(s.graph);
    if (mode == Mode::Prim) s.forest = Prim(s.graph, s.a ? s.a->index : 0);
    if (mode == Mode::Tarjan) s.cuts = Tarjan(s.graph);
    if (mode == Mode::Strong) s.groups = Kosaraju(s.graph);
    if (mode == Mode::Flow && s.a && s.b) {
        s.flow = EdmondsKarp(s.graph, s.a, s.b);
        s.widest = WidestPath(s.graph, s.a, s.b);
    }
    if (mode == Mode::Yen && s.a && s.b) {
        // keep long interactive queries responsive and show only proven ranks
        s.alternatives = Yen(s.graph, s.a, s.b, s.routeCount, 50000000);
    }
    s.analysisUs = (NowNs() - start) / 1000;
    s.started = s.now;
}
