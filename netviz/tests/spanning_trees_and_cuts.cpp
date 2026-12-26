#include "check.h"
#include "suites.h"
#include "fixtures.h"
#include "algorithms/routing/routing.h"
#include "algorithms/connectivity/connectivity.h"
#include "algorithms/flow/flow.h"
#include "algorithms/spanning_trees/forest.h"

void TestTopology() {
    SECTION("forests and cuts across islands, directions and duplicate links");
    Graph g;
    GraphInit(g);
    Forest empty = Prim(g);
    Cuts none = Tarjan(g);
    CHECK(empty.trees == 0 && none.hubs.size == 0);
    ForestFree(empty);
    CutsFree(none);

    BuildGroundTruth(g);
    Forest kr = Kruskal(g);
    CHECK(kr.trees == 5 && kr.links.size == 5 && Near(kr.weight, 14));
    for (int i = 0; i < g.nodes.size; ++i) {
        Forest pr = Prim(g, i);
        CHECK(pr.trees == kr.trees && pr.links.size == kr.links.size && Near(pr.weight, kr.weight));
        ForestFree(pr);
    }
    ForestFree(kr);
    Cuts cuts = Tarjan(g);
    CHECK(cuts.hubs.size == 1 && cuts.hubs.data[0] == GraphFindNode(g, "D")->index);
    CHECK(cuts.bridges.size == 3);
    CutsFree(cuts);
    GraphAddEdge(g, "Y", "X", 3, false);
    cuts = Tarjan(g);
    CHECK(cuts.bridges.size == 3);
    CutsFree(cuts);

    GraphAddEdge(g, "X", "Y", 8, true);
    Node* x = GraphFindNode(g, "X");
    Node* y = GraphFindNode(g, "Y");
    CHECK(NodeFindArc(x, y)->weight == 2 && NodeFindArc(y, x)->weight == 2);
    GraphAddEdge(g, "Y", "X", 0, false);
    CHECK(NodeFindArc(x, y)->weight == 0 && NodeFindArc(y, x)->weight == 0);
    kr = Kruskal(g);
    CHECK(kr.trees == 4 && Near(kr.weight, 14));
    ForestFree(kr);
    GraphDestroy(g);

    GraphInit(g);
    Node* center = GraphAddNode(g, "center", {});
    for (int i = 0; i < 4; ++i) {
        Node* leaf = GraphAddNode(g, std::to_string(i), V3(i, 1, 0));
        GraphAddEdgeNodes(g, center, leaf, 0, true);
    }
    CHECK(RouteScale(g) == 0);
    cuts = Tarjan(g);
    CHECK(cuts.hubs.size == 1 && cuts.hubs.data[0] == 0 && cuts.bridges.size == 4);
    CutsFree(cuts);
    GraphDestroy(g);
}
