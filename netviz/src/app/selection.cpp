#include "app_state.h"
#include "utilities/timer.h"
#include <algorithm>
#include <cstdlib>

static void MeasureLookup(AppState& s, const Node* node) {
    const std::string key = node->id;
    int probes = 0;
    const int hashRepetitions = 2000;

    double startTime = NowNs();

    // keep the compiler from discarding the timing loop
    volatile size_t sink = 0;
    for (int i = 0; i < hashRepetitions; ++i) {
        bool found = (HashTableFind(s.graph.table, key, &probes) != nullptr);
        sink = sink + found;
    }

    double hashNanoseconds = (NowNs() - startTime) / hashRepetitions;

    int nodeCount = s.graph.nodes.size;
    int scanRepetitions = std::clamp(200000 / nodeCount, 2, 2000);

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
    s.m.lookupNs = hashNanoseconds;
    s.m.lookupProbes = probes;
    s.m.scanNs = scanNanoseconds;
}

static void UpdateHops(AppState& s) {
    KHopFree(s.khop);
    std::free(s.hopOf);
    s.hopOf = nullptr;
    s.m.bfsUs = 0;
    if (!s.a) return;

    int nodeCount = s.graph.nodes.size;

    double startTime = NowNs();
    s.khop = BfsKHop(s.graph, s.a, s.k, s.dir);
    s.m.bfsUs = (NowNs() - startTime) / 1e3;

    s.hopOf = static_cast<int*>(std::malloc(sizeof(int) * nodeCount));
    for (int i = 0; i < nodeCount; ++i) s.hopOf[i] = -1;
    for (int i = 0; i < s.khop.count; ++i) {
        s.hopOf[s.khop.nodes[i]] = s.khop.hops[i];
    }
}

void AppRecompute(AppState& s) {
    if (s.mode == Mode::Yen || s.mode == Mode::Flow) AppSetMode(s, s.mode);
    UpdateHops(s);
    PathFree(s.path);
    PathFree(s.astar);
    PathFree(s.fewest);
    if (s.b != nullptr) {
        double startTime = NowNs();
        s.path = DijkstraShortestPath(s.graph, s.a, s.b);
        s.m.dijkstraUs = (NowNs() - startTime) / 1e3;

        startTime = NowNs();
        s.astar = AStar(s.graph, s.a, s.b, s.scale);
        s.m.astarUs = (NowNs() - startTime) / 1e3;
        startTime = NowNs();
        s.fewest = FewestHops(s.graph, s.a, s.b);
        s.m.fewestUs = (NowNs() - startTime) / 1e3;
    }
}

void AppSelectSource(AppState& s, Node* node) {
    s.a = node;
    s.b = nullptr;

    if (node != nullptr) MeasureLookup(s, node);
    if (s.mode == Mode::Prim) AppSetMode(s, s.mode);
    AppRecompute(s);
}

void AppSelectTarget(AppState& s, Node* node) {
    if (s.a == nullptr) {
        AppSelectSource(s, node);
        return;
    }

    if (node == nullptr || node == s.a) return;

    s.b = node;
    MeasureLookup(s, node);
    AppRecompute(s);
}

void AppClearSelection(AppState& s) {
    AppSelectSource(s, nullptr);
}

void AppSetHops(AppState& s, int k) {
    if (k < 1) k = 1;
    if (k > kMaxHops) k = kMaxHops;
    if (k == s.k) return;

    s.k = k;
    UpdateHops(s);
}

void AppCycleDirection(AppState& s) {
    if (s.dir == DIR_BOTH)
        s.dir = DIR_OUT;
    else if (s.dir == DIR_OUT)
        s.dir = DIR_IN;
    else
        s.dir = DIR_BOTH;

    UpdateHops(s);
}

int AppDistinctNeighbors(const Node* n) {
    int count = n->out.size;
    for (int i = 0; i < n->in.size; ++i) {
        if (!NodeFindArc(n, n->in.data[i])) ++count;
    }
    return count;
}
