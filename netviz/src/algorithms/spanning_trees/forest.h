#pragma once
#include "data_structures/graph.h"

struct Link {
    int from, to;
    double weight;
};

struct Forest {
    DynArray<Link> links;
    int trees = 0;
    double weight = 0;
};

// only explicit two way links qualify for a backbone
Forest Kruskal(const Graph& g);
Forest Prim(const Graph& g, int start = 0);

inline void AddLink(Forest& forest, Link link) {
    DynArrayPush(forest.links, link);
    forest.weight += link.weight;
    --forest.trees;
}

inline void ForestFree(Forest& forest) {
    DynArrayFree(forest.links);
    forest = {};
}
