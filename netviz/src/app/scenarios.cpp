#include "app_state.h"
#include "datasets/generator.h"
#include "utilities/timer.h"
#include <cstdio>

static void InstallDataset(AppState& s, Graph& fresh, LoadReport& report, const std::string& label) {
    s.a = s.b = nullptr;
    GraphDestroy(s.graph);
    LoadReportFree(s.report);
    s.graph = fresh;
    s.report = report;
    s.sourceLabel = label;
    s.changes = 0;
    s.leftDown = s.panDown = false;
    s.m = {};
    s.labelsAll = s.graph.nodes.size <= 60;
    s.weights = !s.graph.geo && s.labelsAll;
    s.showGlobe = true;
    s.colorByComponent = false;
    RefreshGraph(s);
    AppResetView(s);
}

static const char* FileNameOnly(const char* path) {
    const char* fileName = path;
    for (const char* p = path; *p != '\0'; ++p) {
        if (*p == '/' || *p == '\\') fileName = p + 1;
    }
    return fileName;
}

bool AppLoadFile(AppState& s, const char* path) {
    Graph freshGraph;
    GraphInit(freshGraph);

    LoadReport report;
    if (!LoadDatasetFile(path, freshGraph, report)) {
        std::fprintf(stderr, "Load failed: %s\n", report.error.c_str());
        for (int i = 0; i < report.messages.size && i < 10; ++i) {
            std::fprintf(stderr, "  line %d: %s\n", report.messages.data[i].line,
                         report.messages.data[i].text);
        }

        AppSetStatus(s, "Load failed: %s", report.error.c_str());
        s.statusUntil = s.now + 8.0;

        LoadReportFree(report);
        GraphDestroy(freshGraph);
        return false;
    }

    const char* fileName = FileNameOnly(path);

    s.synthNodes = 0;

    std::string label = freshGraph.name.empty() ? fileName : freshGraph.name;

    InstallDataset(s, freshGraph, report, label);
    AppSetStatus(s, "Loaded %d nodes, %lld arcs from %s", s.graph.nodes.size, s.graph.arcCount, fileName);
    return true;
}

void AppExample(AppState& s, int index) {
    if (index < 0 || index >= 3) return;
    const Example& demo = examples[index];
    if (!AppLoadFile(s, demo.path)) return;
    s.route = Route::Dijkstra;
    AppSelectSource(s, GraphFindNode(s.graph, demo.from));
    AppSelectTarget(s, GraphFindNode(s.graph, demo.to));
    s.statusUntil = 0;
}

void AppLoadSynthetic(AppState& s, int nodes, unsigned long long seed) {
    Graph freshGraph;
    GraphInit(freshGraph);

    double startTime = NowNs();
    GenerateSyntheticGraph(freshGraph, nodes, seed, 6);

    LoadReport report;
    report.ok = true;
    report.nodesLoaded = freshGraph.nodes.size;
    report.edgesLoaded = static_cast<int>(freshGraph.arcCount / 2);
    report.loadMs = (NowNs() - startTime) / 1e6;

    s.synthNodes = nodes;
    s.synthSeed = seed;

    InstallDataset(s, freshGraph, report, freshGraph.name);
    AppSetStatus(s, "Generated %d nodes (seed %llu) in %.0f ms", nodes, seed, report.loadMs);
}

void AppSyntheticExample(AppState& s) {
    s.route = Route::Dijkstra;
    AppLoadSynthetic(s, kDemoSyntheticNodes, kDemoSyntheticSeed);
}

bool AppReload(AppState& s) {
    if (s.synthNodes > 0) {
        AppLoadSynthetic(s, s.synthNodes, s.synthSeed);
        return true;
    }

    if (s.report.path.empty()) return false;

    // reloading replaces the report and the selected nodes
    std::string path = s.report.path;
    std::string a = s.a ? s.a->id : "";
    std::string b = s.b ? s.b->id : "";
    if (!AppLoadFile(s, path.c_str())) return false;
    if (!a.empty()) AppSelectSource(s, GraphFindNode(s.graph, a));
    if (!b.empty()) AppSelectTarget(s, GraphFindNode(s.graph, b));
    return true;
}
