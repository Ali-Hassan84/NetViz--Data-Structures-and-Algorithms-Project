#include "check.h"
#include "suites.h"
#include "datasets/generator.h"
#include "algorithms/routing/routing.h"
#include "algorithms/connectivity/connectivity.h"
#include "algorithms/flow/flow.h"
#include "algorithms/spanning_trees/forest.h"

void TestScale() {
    SECTION("scale: 100,000 synthetic nodes build, stay bounded, route correctly");
    Graph g;
    GraphInit(g);
    GenerateSyntheticGraph(g, 100000, 42, 6);
    CHECK(g.nodes.size == 100000 && g.table.count == 100000);
    CHECK(HashTableLoadFactor(g.table) <= 0.75);
    HashTableStats s = HashTableComputeStats(g.table);
    CHECK(s.maxChain < 16);
    std::printf("       load factor %.3f  avg chain %.2f  peak chain %zu  avg probes/hit %.2f\n",
                s.loadFactor, s.avgChainUsed, s.maxChain, s.avgProbesHit);
    PathResult p = DijkstraShortestPath(g, GraphFindNode(g, "Node_1"), GraphFindNode(g, "Node_100000"));
    CHECK(p.found && p.length >= 2 && p.totalWeight > 0);
    Forest prim = Prim(g);
    Forest kruskal = Kruskal(g);
    CHECK(prim.links.size == 99999 && kruskal.links.size == 99999);
    CHECK(std::fabs(prim.weight - kruskal.weight) < 0.0001);
    ForestFree(prim);
    ForestFree(kruskal);
    PathFree(p);
    KHopResult k = BfsKHop(g, GraphFindNode(g, "Node_500"), 2, DIR_BOTH);
    CHECK(k.count > 5 && k.count < 200);
    KHopFree(k);
    GraphDestroy(g);
}
