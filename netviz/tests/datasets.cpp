#include "check.h"
#include "suites.h"
#include "fixtures.h"
#include "datasets/generator.h"
#include "algorithms/connectivity/connectivity.h"

void TestParserHappyPath() {
    SECTION("parser: valid file, comments, CRLF, BOM, lowercase, order independence");
    const char* text = "\xEF\xBB\xBF# comment line\r\n"
                       "NAME  My Test Net\r\n"
                       "edge A B 5            # edge before its nodes are declared\r\n"
                       "node A 0 0 0\r\n"
                       "NODE B 10 0 0\t\r\n"
                       "\r\n"
                       "NODE C 0 10 0\n"
                       "EDGE B C 2.5 DIRECTED\n"
                       "DEFAULT_LINK DIRECTED\n"
                       "EDGE C A 1\n";
    Graph g;
    GraphInit(g);
    LoadReport r;
    CHECK(Parse(text, g, r));
    CHECK(r.ok && r.nodesLoaded == 3 && r.edgesLoaded == 3 && LoadReportWarningCount(r) == 0);
    CHECK(g.name == "My Test Net");
    CHECK(g.arcCount == 3);
    const Edge* bc = NodeFindArc(GraphFindNode(g, "B"), GraphFindNode(g, "C"));
    CHECK(bc && Near(bc->weight, 2.5) && !bc->undirectedLink);
    CHECK(NodeFindArc(GraphFindNode(g, "C"), GraphFindNode(g, "B")) == nullptr);
    CHECK(NodeFindArc(GraphFindNode(g, "C"), GraphFindNode(g, "A")) != nullptr);
    CHECK(NodeFindArc(GraphFindNode(g, "A"), GraphFindNode(g, "B")) != nullptr);
    CHECK(NodeFindArc(GraphFindNode(g, "B"), GraphFindNode(g, "A")) == nullptr);
    CHECK(Near(GraphFindNode(g, "B")->pos.x, 10));
    LoadReportFree(r);
    GraphDestroy(g);
}

void TestParserEdgeCases() {
    SECTION("parser: duplicates, missing ids, self loops, bad numbers, malformed lines");
    const char* text = "NODE A 0 0 0\n"
                       "NODE B 1 0 0\n"
                       "NODE C 2 0 0\n"
                       "NODE A 9 9 9\n"
                       "NODE D 1 2\n"
                       "NODE E x y z\n"
                       "NODE F 1 2 nan\n"
                       "NODE G\n"
                       "NODE H\n"
                       "EDGE A B 5\n"
                       "EDGE A B 3\n"
                       "EDGE A Z 1\n"
                       "EDGE Q B 1\n"
                       "EDGE B B 1\n"
                       "EDGE A C -4\n"
                       "EDGE A C abc\n"
                       "EDGE A C\n"
                       "EDGE A C 1 SIDEWAYS\n"
                       "FROBNICATE 1 2 3\n"
                       "EDGE B C 2 DIRECTED\n";
    Graph g;
    GraphInit(g);
    LoadReport r;
    CHECK(Parse(text, g, r));
    CHECK(r.nodesLoaded == 5);
    CHECK(r.duplicateNodes == 1);
    CHECK(r.malformedLines == 3 + 1 + 1 + 1 + 1);
    CHECK(r.missingEndpoints == 2 && r.selfLoops == 1 && r.badWeights == 1 && r.redundantEdges == 1);
    CHECK(r.edgesLoaded == 2);
    CHECK(r.autoPlaced == 2);
    CHECK(Near(NodeFindArc(GraphFindNode(g, "A"), GraphFindNode(g, "B"))->weight, 3));
    CHECK(Near(GraphFindNode(g, "A")->pos.x, 0));
    Node* G = GraphFindNode(g, "G");
    Node* H = GraphFindNode(g, "H");
    CHECK(V3Length(G->pos) > 1.0f && V3Dist(G->pos, H->pos) > 1e-3f);
    CHECK(r.messages.size > 0 && r.messages.size <= kMaxStoredMessages);
    LoadReportFree(r);
    GraphDestroy(g);
}

void TestParserDegenerate() {
    SECTION("parser: empty / garbage / isolated / disconnected / GEO");
    Graph g;
    GraphInit(g);
    LoadReport r;
    CHECK(!Parse("", g, r) && !r.ok);
    CHECK(!Parse("# only comments\n\n   \n", g, r));
    CHECK(!Parse("hello world\nthis is not a dataset\n", g, r));
    CHECK(g.nodes.size == 0);
    GraphDestroy(g);

    GraphInit(g);
    CHECK(Parse("NODE A 0 0 0\nNODE B 1 1 1\nNODE C 2 2 2\n", g, r) && g.arcCount == 0);
    ComponentInfo c = LabelComponents(g);
    CHECK(c.count == 3 && c.largest == 1);
    ComponentInfoFree(c);
    LoadReportFree(r);
    GraphDestroy(g);

    GraphInit(g);
    CHECK(Parse(
        "COORDS GEO\nNODE Origin 0 0\nNODE North 90 0\nNODE East 0 90\nNODE Bad 95 0\nNODE Bad2 0 200\n", g,
        r));
    CHECK(g.geo && g.nodes.size == 3 && r.malformedLines == 2);
    Node* o = GraphFindNode(g, "Origin");
    Node* nth = GraphFindNode(g, "North");
    Node* e = GraphFindNode(g, "East");
    CHECK(Near(o->pos.z, 100, 1e-3) && Near(o->pos.x, 0, 1e-3) && Near(o->pos.y, 0, 1e-3));
    CHECK(Near(nth->pos.y, 100, 1e-3));
    CHECK(Near(e->pos.x, 100, 1e-3));
    LoadReportFree(r);
    GraphDestroy(g);

    GraphInit(g);
    CHECK(!LoadDatasetFile("this/file/does/not/exist.txt", g, r) && !r.error.empty());
    LoadReportFree(r);
    GraphDestroy(g);
}

void TestRoundTrip() {
    SECTION("generator determinism + write/load round trip");
    Graph a;
    GraphInit(a);
    GenerateSyntheticGraph(a, 500, 42, 6);
    Graph b;
    GraphInit(b);
    GenerateSyntheticGraph(b, 500, 42, 6);
    Graph c;
    GraphInit(c);
    GenerateSyntheticGraph(c, 500, 43, 6);
    CHECK(a.nodes.size == 500 && a.arcCount == b.arcCount && a.arcCount > 1000);
    bool same = true;
    for (int i = 0; i < 500; ++i) same = same && a.nodes.data[i]->pos.x == b.nodes.data[i]->pos.x;
    CHECK(same);
    CHECK(a.arcCount != c.arcCount || a.nodes.data[3]->pos.x != c.nodes.data[3]->pos.x);

    ComponentInfo comps = LabelComponents(a);
    CHECK(comps.count == 1);
    ComponentInfoFree(comps);

    GraphAddEdgeNodes(a, a.nodes.data[0], a.nodes.data[1], 5, true, 1234);
    const char* tmp = "netviz_roundtrip_test.txt";
    CHECK(WriteDatasetFile(a, tmp));
    Graph d;
    GraphInit(d);
    LoadReport r;
    CHECK(LoadDatasetFile(tmp, d, r));
    CHECK(d.nodes.size == a.nodes.size && d.arcCount == a.arcCount && LoadReportWarningCount(r) == 0);
    bool weights = true;
    for (int i = 0; i < a.nodes.size; ++i) {
        const Node* na = a.nodes.data[i];
        const Node* nd = GraphFindNode(d, na->id);
        weights = weights && nd && nd->out.size == na->out.size;
        for (int j = 0; weights && j < na->out.size; ++j) {
            const Edge* e = NodeFindArc(nd, GraphFindNode(d, na->out.data[j].to->id));
            weights = weights && e && e->capacityMbps == na->out.data[j].capacityMbps &&
                      Near(e->weight, na->out.data[j].weight, 1e-4);
        }
    }
    CHECK(weights);
    std::remove(tmp);
    LoadReportFree(r);
    GraphDestroy(a);
    GraphDestroy(b);
    GraphDestroy(c);
    GraphDestroy(d);
}
