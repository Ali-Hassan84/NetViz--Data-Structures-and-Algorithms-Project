#include "check.h"
#include "suites.h"
#include "data_structures/graph.h"

void TestGraphEdits() {
    SECTION("graph: edge rules, arc accounting, node removal");
    Graph g;
    GraphInit(g);
    CHECK(GraphAddNode(g, "A", V3(0, 0, 0)) != nullptr);
    CHECK(GraphAddNode(g, "A", V3(1, 1, 1)) == nullptr);
    GraphAddNode(g, "B", V3(1, 0, 0));
    GraphAddNode(g, "C", V3(2, 0, 0));
    CHECK(GraphAddEdge(g, "A", "A", 1, true) == EDGE_SELF_LOOP);
    CHECK(GraphAddEdge(g, "A", "Z", 1, true) == EDGE_MISSING_TARGET);
    CHECK(GraphAddEdge(g, "Z", "A", 1, true) == EDGE_MISSING_SOURCE);
    CHECK(GraphAddEdge(g, "A", "B", -1, true) == EDGE_BAD_WEIGHT);
    CHECK(GraphAddEdge(g, "A", "B", NAN, true) == EDGE_BAD_WEIGHT);
    CHECK(g.arcCount == 0);
    CHECK(GraphAddEdge(g, "A", "B", 5, true) == EDGE_ADDED);
    CHECK(g.arcCount == 2);
    CHECK(GraphAddEdge(g, "A", "B", 3, true) == EDGE_MERGED);
    CHECK(Near(NodeFindArc(GraphFindNode(g, "A"), GraphFindNode(g, "B"))->weight, 3));
    CHECK(Near(NodeFindArc(GraphFindNode(g, "B"), GraphFindNode(g, "A"))->weight, 3));
    CHECK(GraphAddEdge(g, "B", "C", 2, false) == EDGE_ADDED);
    CHECK(GraphFindNode(g, "C")->out.size == 0 && GraphFindNode(g, "C")->in.size == 1);
    CHECK(g.arcCount == 3);
    CHECK(GraphRemoveNode(g, "B"));
    CHECK(g.arcCount == 0 && g.nodes.size == 2 && GraphFindNode(g, "B") == nullptr);
    CHECK(GraphFindNode(g, "A")->out.size == 0 && GraphFindNode(g, "A")->in.size == 0);
    CHECK(GraphFindNode(g, "C")->in.size == 0);
    CHECK(GraphFindNode(g, "A")->index >= 0 && GraphFindNode(g, "C")->index >= 0);
    CHECK(g.nodes.data[GraphFindNode(g, "C")->index] == GraphFindNode(g, "C"));
    CHECK(!GraphRemoveNode(g, "B"));
    GraphAddEdge(g, "A", "C", 1, true);
    CHECK(GraphRemoveEdge(g, "A", "C") && g.arcCount == 0);
    GraphDestroy(g);
}
