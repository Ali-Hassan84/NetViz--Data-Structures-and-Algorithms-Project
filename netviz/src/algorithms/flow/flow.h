#pragma once
#include "data_structures/graph.h"

struct FlowArc {
    int from, to, capacity, used;
    bool cut;
};

struct FlowResult {
    long long total = 0, cutCapacity = 0;
    int augmentations = 0;
    bool* sourceSide = nullptr;
    DynArray<FlowArc> arcs;
    DynArray<int> cut;
};

FlowResult EdmondsKarp(const Graph& g, const Node* source, const Node* target);
void FindMinimumCut(FlowResult& result);
void FlowFree(FlowResult& flow);
