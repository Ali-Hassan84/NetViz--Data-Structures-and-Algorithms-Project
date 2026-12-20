#include "app_state.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../core/timer.h"

// -----------------------------------------------------------------------------
// Status line
// -----------------------------------------------------------------------------

void AppSetStatus(AppState& s, const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::vsnprintf(s.status, sizeof(s.status), format, args);
    va_end(args);
    s.statusUntil = s.now + 6.0;
}

// -----------------------------------------------------------------------------
// Start-up and shutdown
// -----------------------------------------------------------------------------

void AppInit(AppState& s) {
    GraphInit(s.graph);
    s.comps = ComponentInfo();
    s.tableStats = HashTableComputeStats(s.graph.table);
}

// Free the arrays that depend on the current node count.
static void FreeSelectionBuffers(AppState& s) {
    KHopFree(s.khop);
    PathFree(s.path);

    std::free(s.hopOf);
    s.hopOf = nullptr;

    std::free(s.onPath);
    s.onPath = nullptr;
}

void AppShutdown(AppState& s) {
    FreeSelectionBuffers(s);
    ComponentInfoFree(s.comps);
    LoadReportFree(s.report);
    GraphDestroy(s.graph);
}

// -----------------------------------------------------------------------------
// Loading datasets
// -----------------------------------------------------------------------------

// Point the camera at the middle of the scene. For a globe dataset, also turn
// the camera toward the side of the globe that contains the most nodes.
void AppResetView(AppState& s) {
    OrbitCamera camera;
    camera.target = V3(0, 0, 0);
    camera.distance = 330.0f;

    if (s.graph.geo && s.graph.nodes.size > 0) {
        Vec3 sum = V3(0, 0, 0);
        for (int i = 0; i < s.graph.nodes.size; ++i) {
            sum = V3Add(sum, s.graph.nodes.data[i]->scene);
        }

        float length = V3Length(sum);
        if (length > 1e-3f * s.graph.nodes.size) {
            camera.yaw = std::atan2(sum.x, sum.z);

            float pitch = std::asin(sum.y / length);
            if (pitch < -0.9f) pitch = -0.9f;
            if (pitch > 0.9f) pitch = 0.9f;
            camera.pitch = pitch;
        }
    }

    s.cam = camera;
}

// Replace the current graph with a freshly loaded one and reset all derived
// data. The fresh graph and report are moved into AppState; the old ones are
// freed first.
static void InstallDataset(AppState& s, Graph& fresh, LoadReport& report,
                           const std::string& label) {
    AppClearSelection(s);

    GraphDestroy(s.graph);
    LoadReportFree(s.report);
    ComponentInfoFree(s.comps);

    s.graph = fresh;
    s.report = report;
    s.sourceLabel = label;

    s.comps = LabelComponents(s.graph);
    s.tableStats = HashTableComputeStats(s.graph.table);

    int nodeCount = s.graph.nodes.size;

    // Larger graphs get smaller spheres, but never smaller than the size for
    // 100 nodes. This keeps both small and large networks readable.
    int sizeBasis = nodeCount > 100 ? nodeCount : 100;
    s.nodeRadius = 3.0f * std::cbrt(100.0f / static_cast<float>(sizeBasis));

    s.largeMode = (nodeCount > kFullRenderMaxNodes) ||
                  (s.graph.arcCount > kFullRenderMaxArcs);
    s.labelsAll = (nodeCount <= 60);
    s.m = Metrics();

    AppResetView(s);
}

// Return the part of a path after the last '/' or '\'.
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
            std::fprintf(stderr, "  line %d: %s\n",
                         report.messages.data[i].line, report.messages.data[i].text);
        }

        AppSetStatus(s, "Load failed: %s", report.error.c_str());
        s.statusUntil = s.now + 8.0;

        LoadReportFree(report);
        GraphDestroy(freshGraph);
        return false;
    }

    const char* fileName = FileNameOnly(path);

    s.synthNodes = 0;

    std::string label;
    if (freshGraph.name.empty()) {
        label = fileName;
    } else {
        label = freshGraph.name + "  (" + fileName + ")";
    }

    InstallDataset(s, freshGraph, report, label);
    AppSetStatus(s, "Loaded %d nodes, %lld arcs from %s",
                 s.graph.nodes.size, s.graph.arcCount, fileName);
    return true;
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
    AppSetStatus(s, "Generated %d nodes (seed %llu) in %.0f ms",
                 nodes, seed, report.loadMs);
}

bool AppReload(AppState& s) {
    if (s.synthNodes > 0) {
        AppLoadSynthetic(s, s.synthNodes, s.synthSeed);
        return true;
    }

    if (s.report.path.empty()) return false;

    // Copy the path because AppLoadFile will replace s.report.
    std::string path = s.report.path;
    return AppLoadFile(s, path.c_str());
}

// -----------------------------------------------------------------------------
// Selection and measured work
// -----------------------------------------------------------------------------

// Time one hash lookup (averaged over many calls) and one linear scan of the
// node array, so the UI can compare the two.
static void MeasureLookup(AppState& s, const Node* node) {
    const std::string key = node->id;
    int probes = 0;
    const int hashRepetitions = 2000;

    double startTime = NowNs();

    // "volatile" prevents the compiler from removing the repeated lookups.
    volatile size_t sink = 0;
    for (int i = 0; i < hashRepetitions; ++i) {
        bool found = (HashTableFind(s.graph.table, key, &probes) != nullptr);
        sink = sink + found;
    }

    double hashNanoseconds = (NowNs() - startTime) / hashRepetitions;

    // Make the total scan work roughly constant, regardless of node count.
    int nodeCount = s.graph.nodes.size;
    int safeNodeCount = (nodeCount > 0) ? nodeCount : 1;

    int scanRepetitions = 200000 / safeNodeCount;
    if (scanRepetitions < 2) scanRepetitions = 2;
    if (scanRepetitions > 2000) scanRepetitions = 2000;

    startTime = NowNs();
    for (int repetition = 0; repetition < scanRepetitions; ++repetition) {
        for (int i = 0; i < nodeCount; ++i) {
            if (s.graph.nodes.data[i]->id == key) {
                sink = sink + i;
                break;
            }
        }
    }
    double scanNanoseconds = (NowNs() - startTime) / scanRepetitions;

    s.m.hasLookup = true;
    s.m.lookupId = key;
    s.m.lookupNs = hashNanoseconds;
    s.m.lookupProbes = probes;
    s.m.scanNs = scanNanoseconds;
}

// Rebuild the k-hop neighbourhood of A and, when B is set, the shortest route
// from A to B. Also fill the per-node lookup arrays used by the renderer.
void AppRecompute(AppState& s) {
    FreeSelectionBuffers(s);
    s.m.bfsUs = 0.0;
    s.m.dijkstraUs = 0.0;

    if (s.a == nullptr) return;

    int nodeCount = s.graph.nodes.size;

    double startTime = NowNs();
    s.khop = BfsKHop(s.graph, s.a, s.k, s.dir);
    s.m.bfsUs = (NowNs() - startTime) / 1e3;

    // hopOf[nodeIndex] = hops from A, or -1 if outside the k-hop set.
    s.hopOf = static_cast<int*>(std::malloc(sizeof(int) * nodeCount));
    for (int i = 0; i < nodeCount; ++i) s.hopOf[i] = -1;
    for (int i = 0; i < s.khop.count; ++i) {
        s.hopOf[s.khop.nodes[i]] = s.khop.hops[i];
    }

    if (s.b != nullptr) {
        startTime = NowNs();
        s.path = DijkstraShortestPath(s.graph, s.a, s.b);
        s.m.dijkstraUs = (NowNs() - startTime) / 1e3;

        // onPath[nodeIndex] = 1 when the node lies on the shortest path.
        s.onPath = static_cast<unsigned char*>(std::calloc(nodeCount, 1));
        for (int i = 0; i < s.path.length; ++i) {
            s.onPath[s.path.nodes[i]] = 1;
        }
    }
}

void AppSelectSource(AppState& s, Node* node) {
    s.a = node;
    s.b = nullptr;

    if (node != nullptr) MeasureLookup(s, node);
    AppRecompute(s);
}

void AppSelectTarget(AppState& s, Node* node) {
    if (s.a == nullptr) {
        AppSelectSource(s, node);
        return;
    }

    // The route needs two different endpoints.
    if (node == nullptr || node == s.a) return;

    s.b = node;
    MeasureLookup(s, node);
    AppRecompute(s);
}

void AppClearSelection(AppState& s) {
    s.a = nullptr;
    s.b = nullptr;
    FreeSelectionBuffers(s);
    s.m.bfsUs = 0.0;
    s.m.dijkstraUs = 0.0;
}

void AppSetHops(AppState& s, int k) {
    if (k < 1) k = 1;
    if (k > kMaxHops) k = kMaxHops;
    if (k == s.k) return;

    s.k = k;
    AppRecompute(s);
}

void AppCycleDirection(AppState& s) {
    if (s.dir == DIR_BOTH)      s.dir = DIR_OUT;
    else if (s.dir == DIR_OUT)  s.dir = DIR_IN;
    else                        s.dir = DIR_BOTH;

    AppRecompute(s);
}

void AppDeleteSelected(AppState& s) {
    if (s.a == nullptr) return;

    // Copy the ID because clearing the selection frees the node.
    std::string id = s.a->id;

    AppClearSelection(s);

    double startTime = NowNs();
    GraphRemoveNode(s.graph, id);
    double microseconds = (NowNs() - startTime) / 1e3;

    ComponentInfoFree(s.comps);
    s.comps = LabelComponents(s.graph);
    s.tableStats = HashTableComputeStats(s.graph.table);

    AppSetStatus(s, "Deleted '%s' and its links in %.1f us (F5 reloads the dataset)",
                 id.c_str(), microseconds);
}

// Count distinct nodes connected to n by an arc in either direction.
int AppDistinctNeighbors(const Node* n) {
    // Every outgoing neighbour is different from every other outgoing one.
    int distinct = n->out.size;

    for (int i = 0; i < n->in.size; ++i) {
        const Node* source = n->in.data[i];

        // If source -> n belongs to an undirected link, n -> source was already
        // counted as an outgoing neighbour, so skip it here.
        const Edge* incomingArc = NodeFindArc(source, n);
        if (incomingArc != nullptr && incomingArc->undirectedLink) continue;

        // Count a one-way incoming link unless n also has an arc back.
        if (NodeFindArc(n, source) == nullptr) ++distinct;
    }

    return distinct;
}
