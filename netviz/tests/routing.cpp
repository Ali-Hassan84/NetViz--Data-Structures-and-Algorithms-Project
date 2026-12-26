#include "check.h"
#include "suites.h"
#include "fixtures.h"
#include "algorithms/routing/routing.h"
#include "algorithms/connectivity/connectivity.h"
#include "algorithms/flow/flow.h"
#include "algorithms/spanning_trees/forest.h"
#include "utilities/random.h"
#include <algorithm>

void TestAlgorithms() {
    SECTION("BFS / Dijkstra / components vs hand computed answers");
    Graph g;
    GraphInit(g);
    BuildGroundTruth(g);
    Node* A = GraphFindNode(g, "A");

    KHopResult k1 = BfsKHop(g, A, 1, DIR_BOTH);
    CHECK(k1.count == 3 && k1.maxHop == 1);
    KHopResult k2 = BfsKHop(g, A, 2, DIR_BOTH);
    CHECK(k2.count == 4);
    KHopResult k3 = BfsKHop(g, A, 3, DIR_BOTH);
    CHECK(k3.count == 5 && k3.maxHop == 3);
    KHopResult kAll = BfsKHop(g, A, -1, DIR_BOTH);
    CHECK(kAll.count == 5);
    CHECK(k3.nodes[0] == A->index && k3.hops[0] == 0);
    for (int i = 0; i < k3.count; ++i) {
        const std::string& id = g.nodes.data[k3.nodes[i]]->id;
        int want = id == "A" ? 0 : (id == "B" || id == "C") ? 1 : id == "D" ? 2 : 3;
        CHECK(k3.hops[i] == want);
    }
    KHopFree(k1);
    KHopFree(k2);
    KHopFree(k3);
    KHopFree(kAll);

    Node* Y = GraphFindNode(g, "Y");
    Node* X = GraphFindNode(g, "X");
    KHopResult o = BfsKHop(g, Y, 3, DIR_OUT);
    CHECK(o.count == 1);
    KHopFree(o);
    KHopResult in = BfsKHop(g, Y, 3, DIR_IN);
    CHECK(in.count == 2);
    KHopFree(in);
    KHopResult both = BfsKHop(g, X, 1, DIR_BOTH);
    CHECK(both.count == 2);
    KHopFree(both);

    Node* E = GraphFindNode(g, "E");
    Node* F = GraphFindNode(g, "F");
    PathResult p = DijkstraShortestPath(g, A, E);
    CHECK(p.found && Near(p.totalWeight, 7) && PathString(g, p) == "ABCDE");
    CHECK(p.length == 5);
    PathFree(p);
    p = DijkstraShortestPath(g, E, A);
    CHECK(p.found && Near(p.totalWeight, 7) && PathString(g, p) == "EDCBA");
    PathFree(p);
    p = DijkstraShortestPath(g, A, F);
    CHECK(!p.found && p.nodes == nullptr);
    PathFree(p);
    p = DijkstraShortestPath(g, A, GraphFindNode(g, "G"));
    CHECK(!p.found);
    PathFree(p);
    p = DijkstraShortestPath(g, A, A);
    CHECK(p.found && p.length == 1 && Near(p.totalWeight, 0));
    PathFree(p);
    p = DijkstraShortestPath(g, X, Y);
    CHECK(p.found && Near(p.totalWeight, 2));
    PathFree(p);
    p = DijkstraShortestPath(g, Y, X);
    CHECK(!p.found);
    PathFree(p);

    ComponentInfo c = LabelComponents(g);
    CHECK(c.count == 4 && c.largest == 5);
    CHECK(GraphFindNode(g, "A")->component == GraphFindNode(g, "E")->component);
    CHECK(GraphFindNode(g, "A")->component != GraphFindNode(g, "F")->component);
    CHECK(GraphFindNode(g, "X")->component == GraphFindNode(g, "Y")->component);
    ComponentInfoFree(c);

    Graph empty;
    GraphInit(empty);
    ComponentInfo ce = LabelComponents(empty);
    CHECK(ce.count == 0);
    ComponentInfoFree(ce);
    GraphDestroy(empty);
    GraphDestroy(g);
}

void TestDijkstraRandomAgainstBellmanFord() {
    SECTION("Dijkstra vs Bellman Ford on random graphs");
    Rng rng;
    RngSeed(rng, 7);
    bool ok = true;
    for (int round = 0; round < 25 && ok; ++round) {
        Graph g;
        GraphInit(g);
        int n = 30;
        for (int i = 0; i < n; ++i) GraphAddNode(g, "n" + std::to_string(i), V3(i, i % 4, i % 7));
        for (int i = 0; i < 70; ++i)
            GraphAddEdgeNodes(g, g.nodes.data[RngInt(rng, n)], g.nodes.data[RngInt(rng, n)],
                              1 + RngInt(rng, 20), RngInt(rng, 2) == 0);
        Forest pr = Prim(g, round);
        Forest kr = Kruskal(g);
        CHECK(pr.trees == kr.trees && Near(pr.weight, kr.weight));
        ForestFree(pr);
        ForestFree(kr);
        double scale = RouteScale(g);
        double dist[30];
        for (int i = 0; i < n; ++i) dist[i] = 1e18;
        dist[0] = 0;
        for (int it = 0; it < n; ++it)
            for (int u = 0; u < n; ++u)
                for (int e = 0; e < g.nodes.data[u]->out.size; ++e) {
                    const Edge& ed = g.nodes.data[u]->out.data[e];
                    if (dist[u] + ed.weight < dist[ed.to->index]) dist[ed.to->index] = dist[u] + ed.weight;
                }
        for (int v = 0; v < n; ++v) {
            PathResult p = DijkstraShortestPath(g, g.nodes.data[0], g.nodes.data[v]);
            PathResult a = AStar(g, g.nodes.data[0], g.nodes.data[v], scale);
            CHECK(a.found == p.found && Near(a.totalWeight, p.totalWeight));
            PathFree(a);
            if (dist[v] > 1e17)
                ok = ok && !p.found;
            else
                ok = ok && p.found && Near(p.totalWeight, dist[v]);
            PathFree(p);
        }
        GraphDestroy(g);
    }
    CHECK(ok);
}
