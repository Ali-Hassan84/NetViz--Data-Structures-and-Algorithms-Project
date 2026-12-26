#include "check.h"
#include "suites.h"
#include "algorithms/connectivity/connectivity.h"

// a recursive traversal could exhaust the call stack here
void TestDeepDFS() {
    SECTION("iterative dfs on a chain of 100000 nodes");
    Graph g;
    GraphInit(g);
    for (int i = 0; i < 100000; ++i) {
        Node* node = GraphAddNode(g, std::to_string(i), {});
        if (i) GraphAddEdgeNodes(g, g.nodes.data[i - 1], node, 1, true);
    }
    Cuts cuts = Tarjan(g);
    StrongGroups groups = Kosaraju(g);
    CHECK(groups.sizes.size == 1 && groups.largest == 100000);
    GroupsFree(groups);
    CHECK(cuts.bridges.size == 99999 && cuts.hubs.size == 99998);
    CutsFree(cuts);
    GraphDestroy(g);
}
