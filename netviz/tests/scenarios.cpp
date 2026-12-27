#include "check.h"
#include "suites.h"
#include "app/app_state.h"
#include "geometry/picking.h"

void TestScenarios() {
    SECTION("route comparisons and outages on the bundled networks");
    AppState s;
    AppInit(s);
    AppExample(s, 0);
    CHECK(s.graph.geo && s.path.found && s.fewest.found && s.astar.found);
    CHECK(s.path.totalWeight == 188 && s.path.length == 6);
    CHECK(s.fewest.totalWeight == 236 && s.fewest.length == 2);
    CHECK(s.astar.totalWeight == 188 && s.scale > 0);
    CHECK(Near(SurfaceKm(V3(1, 0, 0), V3(-1, 0, 0)), 6371 * std::acos(-1.0)));
    CHECK(!GlobeVisible(V3(0, 0, -100), V3(0, 0, 330)));
    CHECK(GlobeVisible(V3(0, 0, 100), V3(0, 0, 330)));
    AppSetMode(s, Mode::Yen);
    CHECK(s.alternatives.paths.size == 3 && s.alternatives.paths.data[1].totalWeight == 202);
    s.rank = 2;
    CHECK(ActivePath(s).totalWeight == 210);
    AppSetMode(s, Mode::Flow);
    CHECK(s.flow.total == 260 && s.widest.totalWeight == 90);
    AppDisableNode(s, GraphFindNode(s.graph, "Warsaw"));
    CHECK(s.flow.total == 150 && s.widest.totalWeight == 60);
    CHECK(!IndexedFind(s.index, s.graph, "Warsaw"));
    CHECK(s.path.found && s.path.totalWeight == 212 && s.astar.totalWeight == s.path.totalWeight);
    CHECK(s.a && s.b && s.changes == 1);
    CHECK(AppReload(s) && s.path.totalWeight == 188 && s.changes == 0);

    CHECK(s.flow.total == 260 && IndexedFind(s.index, s.graph, "Warsaw"));
    AppExample(s, 1);
    CHECK(s.a && s.b && s.a->router && s.b->router);
    AppSetMode(s, Mode::Kruskal);
    CHECK(s.forest.trees == 1 && s.forest.links.size == 9 && s.forest.weight == 19);
    AppSetMode(s, Mode::Prim);
    CHECK(s.forest.weight == 19 && s.forest.links.data[0].from == s.a->index);
    AppSetMode(s, Mode::Tarjan);
    CHECK(s.cuts.hubs.size == 2 && s.cuts.bridges.size == 1);
    AppCutLink(s);
    CHECK(s.comps.count == 2 && !s.path.found && !s.astar.found && !s.fewest.found);
    CHECK(s.cuts.hubs.size == 0 && s.cuts.bridges.size == 0);
    CHECK(AppReload(s) && s.comps.count == 1 && s.path.totalWeight == 5);
    AppDeleteSelected(s);
    CHECK(s.comps.count == 2 && !s.a && !s.b && s.graph.nodes.size == 9);

    AppExample(s, 2);
    CHECK(s.comps.count == 2 && s.path.found && s.path.totalWeight == 8);
    AppSetMode(s, Mode::Strong);
    CHECK(s.groups.sizes.size == 5 && s.groups.largest == 6);
    CHECK(s.groups.group[s.a->index] != s.groups.group[s.b->index]);
    AppSetMode(s, Mode::Flow);
    CHECK(s.flow.total == 80 && s.flow.cut.size == 2 && s.widest.totalWeight == 55);
    AppSimulateCut(s);
    CHECK(s.flow.total == 0 && !s.path.found && !s.widest.found);
    CHECK(AppReload(s) && s.flow.total == 80 && s.flow.cut.size == 2);
    AppSetMode(s, Mode::Yen);
    s.rank = 2;
    AppDisableNode(s, GraphFindNode(s.graph, "Gateway"));
    CHECK(!s.alternatives.paths.size && s.rank == 0);
    CHECK(AppReload(s) && s.alternatives.paths.size == 3);
    AppSetMode(s, Mode::Prim);
    CHECK(s.forest.trees == 6 && s.forest.links.size == 5 && s.forest.weight == 11);
    AppSelectSource(s, GraphFindNode(s.graph, "Archive"));
    AppSelectTarget(s, GraphFindNode(s.graph, "ICU"));
    CHECK(!s.path.found && !s.astar.found && !s.fewest.found);
    while (s.graph.nodes.size) AppDisableNode(s, s.graph.nodes.data[0]);
    CHECK(s.comps.count == 0 && s.forest.trees == 0 && !s.a && !s.b);

    // the 100K button loads the same seeded network as --synthetic 100000 42
    AppSyntheticExample(s);
    CHECK(s.graph.nodes.size == kDemoSyntheticNodes && s.synthNodes == kDemoSyntheticNodes);
    CHECK(s.synthSeed == kDemoSyntheticSeed && s.comps.count == 1 && s.largeMode);
    CHECK(AppReload(s) && s.graph.nodes.size == kDemoSyntheticNodes);
    AppExample(s, 0);
    CHECK(s.synthNodes == 0 && s.graph.geo && s.path.found);
    AppShutdown(s);
}
