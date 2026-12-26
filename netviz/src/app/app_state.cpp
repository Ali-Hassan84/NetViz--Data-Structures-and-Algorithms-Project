#include "app_state.h"
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

void AppSetStatus(AppState& s, const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::vsnprintf(s.status, sizeof(s.status), format, args);
    va_end(args);
    s.statusUntil = s.now + 6.0;
}

void AppInit(AppState& s) {
    GraphInit(s.graph);
    s.comps = ComponentInfo();
    s.tableStats = HashTableComputeStats(s.graph.table);
}

static void FreeSelectionBuffers(AppState& s) {
    KHopFree(s.khop);
    PathFree(s.path);

    std::free(s.hopOf);
    s.hopOf = nullptr;

    PathFree(s.astar);
    PathFree(s.fewest);
}

void AppShutdown(AppState& s) {
    FreeAnalysis(s);
    IndexFree(s.index);
    FreeSelectionBuffers(s);
    ComponentInfoFree(s.comps);
    LoadReportFree(s.report);
    GraphDestroy(s.graph);
}

// node removal can change indices, so rebuild all indexed results together
void RefreshGraph(AppState& s) {
    s.search = {};
    BuildIndex(s.index, s.graph);
    s.showHelp = s.showNeighbors = s.showReport = false;
    ComponentInfoFree(s.comps);
    s.comps = LabelComponents(s.graph);
    s.tableStats = HashTableComputeStats(s.graph.table);
    // compute the distance bound once per graph edit
    s.scale = RouteScale(s.graph);
    int count = s.graph.nodes.size;
    s.largeMode = count > kFullRenderMaxNodes || s.graph.arcCount > kFullRenderMaxArcs;
    s.nodeRadius = 3 * std::cbrt(100.f / std::max(100, count));
    if (!s.graph.geo && count <= 60) s.nodeRadius = 6.5f;
    if (s.mode != Mode::Yen && s.mode != Mode::Flow) AppSetMode(s, s.mode);
    AppRecompute(s);
}
