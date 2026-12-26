#include "check.h"
#include "suites.h"
#include "fixtures.h"
#include "algorithms/routing/routing.h"
#include "algorithms/connectivity/connectivity.h"
#include "algorithms/flow/flow.h"
#include "algorithms/spanning_trees/forest.h"
#include "utilities/random.h"
#include <algorithm>
#include <climits>
#include <vector>

static void EnumerateRoutes(const Node* u, const Node* goal, int visited, double cost, int width,
                            std::vector<double>& costs, int& widest) {
    if (u == goal) {
        costs.push_back(cost);
        widest = std::max(width, widest);
        return;
    }
    visited |= 1 << u->index;
    for (int i = 0; i < u->out.size; ++i) {
        const Edge& edge = u->out.data[i];
        if (visited & (1 << edge.to->index)) continue;
        EnumerateRoutes(edge.to, goal, visited, cost + edge.weight, std::min(width, edge.capacityMbps), costs,
                        widest);
    }
}

void TestNetworkOracles() {
    SECTION("compare paths, cuts and strong groups to exhaustive results");
    constexpr int n = 6;
    Rng rng;
    RngSeed(rng, 617);
    for (int round = 0; round < 80; ++round) {
        Graph g;
        GraphInit(g);
        bool reach[n][n] = {};
        for (int i = 0; i < n; ++i) GraphAddNode(g, std::to_string(i), {});
        Node** nodes = g.nodes.data;
        for (int i = 0; i < n; ++i) {
            reach[i][i] = true;
            for (int j = 0; j < n; ++j) {
                if (i == j || RngInt(rng, 100) >= unsigned(12 + round % 65)) continue;
                double cost = RngInt(rng, 6);
                int cap = RngInt(rng, 15);
                GraphAddEdgeNodes(g, nodes[i], nodes[j], cost, false, cap);
                reach[i][j] = true;
            }
        }
        for (int k = 0; k < n; ++k)
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < n; ++j) reach[i][j] |= reach[i][k] && reach[k][j];
        StrongGroups groups = Kosaraju(g);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                CHECK((groups.group[i] == groups.group[j]) == (reach[i][j] && reach[j][i]));
        GroupsFree(groups);

        std::vector<double> costs;
        int widest = 0;
        EnumerateRoutes(nodes[0], nodes[n - 1], 0, 0, INT_MAX, costs, widest);
        std::sort(costs.begin(), costs.end());
        int k = 1 + round % 10;
        Alternatives routes = Yen(g, nodes[0], nodes[n - 1], k);
        CHECK(routes.paths.size == std::min(k, int(costs.size())));
        for (int i = 0; i < routes.paths.size; ++i) {
            const auto& path = routes.paths.data[i];
            CHECK(i < int(costs.size()) && path.totalWeight == costs[i]);
            CHECK(path.nodes[0] == 0 && path.nodes[path.length - 1] == n - 1);
            double sum = 0;
            int seen = 0;
            for (int j = 0; j < path.length; ++j) {
                int v = path.nodes[j];
                CHECK(!(seen & (1 << v)));
                seen |= 1 << v;
                if (j) {
                    const Edge* e = NodeFindArc(nodes[path.nodes[j - 1]], nodes[v]);
                    CHECK(e != nullptr);
                    if (e) sum += e->weight;
                }
            }
            CHECK(sum == path.totalWeight);
            for (int j = 0; j < i; ++j) CHECK(PathString(g, path) != PathString(g, routes.paths.data[j]));
        }
        AlternativesFree(routes);
        PathResult single = WidestPath(g, nodes[0], nodes[n - 1]);
        CHECK(single.found == (widest > 0) && single.totalWeight == widest);
        PathFree(single);
        // enumerate all possible source sides containing vertex zero and excluding the target
        long long minimum = LLONG_MAX;
        for (int side = 1; side < (1 << (n - 1)); side += 2) {
            long long cut = 0;
            for (int i = 0; i < n; ++i) {
                if (!(side & (1 << i))) continue;
                for (int j = 0; j < n; ++j) {
                    const Edge* e = NodeFindArc(nodes[i], nodes[j]);
                    if (e && !(side & (1 << j))) cut += e->capacityMbps;
                }
            }
            minimum = std::min(minimum, cut);
        }
        FlowResult flow = EdmondsKarp(g, nodes[0], nodes[n - 1]);
        CHECK(flow.total == minimum && flow.cutCapacity == minimum && flow.total >= widest);
        CHECK(flow.sourceSide[0] && !flow.sourceSide[n - 1]);
        long long balance[n] = {};
        for (int i = 0; i < flow.arcs.size; ++i) {
            const auto& e = flow.arcs.data[i];
            CHECK(e.used >= 0 && e.used <= e.capacity);
            CHECK(!e.cut || e.used == e.capacity);
            CHECK(e.cut == (flow.sourceSide[e.from] && !flow.sourceSide[e.to]));
            balance[e.from] += e.used;
            balance[e.to] -= e.used;
        }
        CHECK(balance[0] == minimum && balance[n - 1] == -minimum);
        for (int i = 1; i < n - 1; ++i) CHECK(balance[i] == 0);
        FlowFree(flow);
        GraphDestroy(g);
    }
}
