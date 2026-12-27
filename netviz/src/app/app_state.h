#pragma once
#include "algorithms/routing/routing.h"
#include "algorithms/connectivity/connectivity.h"
#include "algorithms/flow/flow.h"
#include "algorithms/spanning_trees/forest.h"
#include "data_structures/search_index.h"
#include "datasets/dataset.h"
#include "geometry/orbit_camera.h"
#include <string>

const int kFullRenderMaxNodes = 3000;
const long long kFullRenderMaxArcs = 30000;
const int kMaxHighlightNodes = 3000;
const int kMaxHighlightEdges = 20000;
const int kMaxHops = 30;

// the 100K scenario in the left panel matches netviz --synthetic 100000 42
const int kDemoSyntheticNodes = 100000;
const unsigned long long kDemoSyntheticSeed = 42ULL;

struct SearchBox {
    bool active = false;
    char text[129] = {0};
    int len = 0;
    int slot = 0;
    Node* suggestions[6] = {nullptr};
    int suggestionCount = 0;
    int highlighted = 0;
    bool prefix = false, possible = false;
};

struct Metrics {
    bool hasLookup = false;

    double lookupNs = 0.0;
    int lookupProbes = 0;
    double scanNs = 0.0;
    double bfsUs = 0.0;
    double dijkstraUs = 0.0, astarUs = 0.0, fewestUs = 0.0;
    double pickUs = 0.0;
    bool hasPick = false;
};

enum class Mode { Route, Kruskal, Prim, Tarjan, Yen, Flow, Strong };
enum class Route { Dijkstra, AStar, BFS };

struct Example {
    const char* title;
    const char* path;
    const char* from;
    const char* to;
};
inline constexpr Example examples[] = {{"Global backbone", "data/backbone.txt", "London", "Singapore"},
                                       {"Campus fibre", "data/campus.txt", "Core", "East"},
                                       {"Hospital telemetry", "data/hospital.txt", "ICU", "Archive"}};

struct AppState {
    // dataset and lookup indexes
    Graph graph;
    LoadReport report;
    std::string sourceLabel;
    int synthNodes = 0;
    unsigned long long synthSeed = 0;
    int changes = 0;
    SearchIndex index;
    HashTableStats tableStats;
    ComponentInfo comps;

    // selected endpoints and routing results
    Node* a = nullptr;
    Node* b = nullptr;
    int k = 1;
    Direction dir = DIR_BOTH;
    KHopResult khop;
    int* hopOf = nullptr;
    double scale = 0;
    Route route = Route::Dijkstra;
    PathResult path, astar, fewest;
    Alternatives alternatives;
    int routeCount = 3, rank = 0;

    // the active analysis owns its results until the mode changes
    Mode mode = Mode::Route;
    StrongGroups groups;
    FlowResult flow;
    PathResult widest;
    Forest forest;
    Cuts cuts;
    int cutPage = 0;
    Metrics m;
    double analysisUs = 0;
    double started = 0;

    // camera and display options
    OrbitCamera cam;
    float nodeRadius = 3.0f;
    bool largeMode = false;
    bool models = true;
    bool weights = false;
    bool showWidest = false;
    bool showTraffic = true;
    bool colorByComponent = false;
    bool labelsAll = true;
    bool showGlobe = true;
    bool showNeighbors = false;
    bool showHelp = false;
    bool showReport = false;
    SearchBox search;

    double now = 0.0;
    char status[160] = {0};
    double statusUntil = 0.0;

    bool leftDown = false, panDown = false;
    float dragDist = 0.0f;
};

void AppInit(AppState& s);
void AppShutdown(AppState& s);
void AppSetStatus(AppState& s, const char* fmt, ...);
void RefreshGraph(AppState& s);

bool AppLoadFile(AppState& s, const char* path);
void AppLoadSynthetic(AppState& s, int nodes, unsigned long long seed);
bool AppReload(AppState& s);
void AppExample(AppState& s, int index);
void AppSyntheticExample(AppState& s);

void AppResetView(AppState& s);
void AppFocus(AppState& s, const Node* node);

void AppSelectSource(AppState& s, Node* n);
void AppSelectTarget(AppState& s, Node* n);
void AppClearSelection(AppState& s);
void AppSetHops(AppState& s, int k);
void AppCycleDirection(AppState& s);
void AppRecompute(AppState& s);

int AppDistinctNeighbors(const Node* n);

void FreeAnalysis(AppState& s);
void AppSetMode(AppState& s, Mode mode);
const PathResult& ActivePath(const AppState& s);
int VisibleLinks(const AppState& s);

void AppDeleteSelected(AppState& s);
void AppCutLink(AppState& s);
void AppSimulateCut(AppState& s);
void AppDisableNode(AppState& s, Node* node);
