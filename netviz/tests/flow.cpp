#include "check.h"
#include "suites.h"
#include "fixtures.h"
#include "algorithms/routing/routing.h"
#include "algorithms/flow/flow.h"
#include <climits>

void TestResidualAndCapacity() {
    SECTION("reverse residual arcs, integer limits and capacity parsing");
    Graph g;
    GraphInit(g);
    LoadReport r;
    CHECK(Parse("NODE A\nNODE B\nNODE C\nNODE D\nNODE E\nNODE F\n"
                "DEFAULT_LINK DIRECTED\n"
                "EDGE A B 1 1\nEDGE A C 1 1\nEDGE B D 1 1\nEDGE B E 1 1\n"
                "EDGE C D 1 1\nEDGE D F 1 1\nEDGE E F 1 1\n"
                "EDGE F A 7\nEDGE A F 2 1.5\nEDGE F B 1 -2\nEDGE F D 3 2147483648\n",
                g, r));
    CHECK(r.malformedLines == 3 && g.arcCount == 8);
    Node** v = g.nodes.data;
    CHECK(NodeFindArc(v[5], v[0])->capacityMbps == defaultCapacityMbps);
    FlowResult f = EdmondsKarp(g, v[0], v[5]);
    CHECK(f.total == 2 && f.augmentations == 2 && f.cutCapacity == 2);
    for (int i = 0; i < f.arcs.size; ++i) {
        const FlowArc& e = f.arcs.data[i];
        if (e.from == 1 && e.to == 3) CHECK(e.used == 0);
    }
    FindMinimumCut(f);
    CHECK(f.total == f.cutCapacity && f.cut.size == 2);
    FlowFree(f);
    Alternatives limited = Yen(g, v[0], v[5], 3, 1);
    CHECK(limited.limited && limited.paths.size == 1);
    AlternativesFree(limited);
    Alternatives same = Yen(g, v[0], v[0], 3);
    CHECK(same.paths.size == 1 && same.paths.data[0].length == 1);
    AlternativesFree(same);
    CHECK(!Yen(g, v[0], v[5], 0).paths.size);
    CHECK(!EdmondsKarp(g, v[1], v[1]).sourceSide);
    CHECK(GraphAddEdgeNodes(g, v[0], v[1], 0, false, -1) == EDGE_BAD_CAPACITY);
    for (int i = 1; i <= 2; ++i) {
        GraphAddEdgeNodes(g, v[0], v[i], 1, true, INT_MAX);
        GraphAddEdgeNodes(g, v[i], v[5], 1, true, INT_MAX);
    }
    f = EdmondsKarp(g, v[0], v[5]);
    CHECK(f.total == 2LL * INT_MAX && f.total == f.cutCapacity);
    FlowFree(f);
    LoadReportFree(r);
    GraphDestroy(g);
}
