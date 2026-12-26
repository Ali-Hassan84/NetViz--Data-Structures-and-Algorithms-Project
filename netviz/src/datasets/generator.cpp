#include "geometry/layout.h"
#include "datasets/generator.h"
#include <cmath>
#include <cstdio>
#include "utilities/random.h"

namespace {

const int kMinNeighborWindow = 8;
const int kMaxNeighborWindow = 200;

void AddSyntheticLink(Graph& g, int a, int b, Rng& rng) {
    Node* first = g.nodes.data[a];
    Node* second = g.nodes.data[b];

    double latency = 0.1 * V3Dist(first->pos, second->pos) + 1.0 + RngDouble(rng) * 4.0;
    double roundedLatency = std::round(latency * 100.0) / 100.0;

    GraphAddEdgeNodes(g, first, second, roundedLatency, true);
}

}

void GenerateSyntheticGraph(Graph& g, int n, uint64_t seed, int avgDegree) {
    if (n < 1) return;
    if (avgDegree < 2) avgDegree = 2;

    Rng rng;
    RngSeed(rng, seed);

    char name[48];
    std::snprintf(name, sizeof(name), "Synthetic %d nodes (seed %llu)", n,
                  static_cast<unsigned long long>(seed));
    g.name = name;

    for (int i = 0; i < n; ++i) {
        double y = 1.0 - 2.0 * (i + 0.5) / n;
        double ringRadius = std::sqrt(1.0 - y * y);
        // space points around the sphere using the golden angle
        double angle = i * 2.39996322972865332;
        double radius = 100.0 * (1.0 + (RngDouble(rng) - 0.5) * 0.08);

        char id[24];
        std::snprintf(id, sizeof(id), "Node_%d", i + 1);

        Vec3 position =
            V3(static_cast<float>(radius * std::cos(angle) * ringRadius), static_cast<float>(radius * y),
               static_cast<float>(radius * std::sin(angle) * ringRadius));
        GraphAddNode(g, id, position);
    }

    // start with a chain so the random links can never leave an island
    for (int i = 0; i + 1 < n; ++i) {
        AddSyntheticLink(g, i, i + 1, rng);
    }

    int extraLinksPerNode = (avgDegree - 2) / 2;

    int neighborWindow = n / 10;
    if (neighborWindow < kMinNeighborWindow) neighborWindow = kMinNeighborWindow;
    if (neighborWindow > kMaxNeighborWindow) neighborWindow = kMaxNeighborWindow;

    for (int i = 0; i < n; ++i) {
        for (int k = 0; k < extraLinksPerNode; ++k) {
            int offset = static_cast<int>(RngInt(rng, static_cast<uint32_t>(neighborWindow)));
            int j = i + 2 + offset;

            if (j < n) {
                AddSyntheticLink(g, i, j, rng);
            }
        }

        if (RngInt(rng, 100) == 0 && n > 2) {
            int j = static_cast<int>(RngInt(rng, static_cast<uint32_t>(n)));
            AddSyntheticLink(g, i, j, rng);
        }
    }

    GraphFitScene(g);
}
