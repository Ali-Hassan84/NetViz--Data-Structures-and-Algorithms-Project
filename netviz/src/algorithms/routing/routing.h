#pragma once
#include "data_structures/graph.h"
#include "path.h"

struct KHopResult {
    int* nodes = nullptr;
    int* hops = nullptr;
    int count = 0;
    int maxHop = 0;
};
// a negative radius visits every reachable node
KHopResult BfsKHop(const Graph& g, const Node* start, int k, Direction dir);
void KHopFree(KHopResult& r);

PathResult FewestHops(const Graph& g, const Node* src, const Node* dst);
PathResult DijkstraShortestPath(const Graph& g, const Node* src, const Node* dst);

double SurfaceKm(Vec3 a, Vec3 b);
double RouteScale(const Graph& g);
// pass the scale computed for this version of the graph
PathResult AStar(const Graph& g, const Node* src, const Node* dst, double scale);

struct Alternatives {
    DynArray<PathResult> paths;
    bool limited = false;
};

Alternatives Yen(const Graph& g, const Node* src, const Node* dst, int k, long long workBudget = 0);
void AlternativesFree(Alternatives& routes);

// total weight here measures the narrowest link in mbps
PathResult WidestPath(const Graph& g, const Node* source, const Node* target);
