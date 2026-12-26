#pragma once
#include "data_structures/graph.h"

struct ComponentInfo {
    int count = 0;
    int largest = 0;
    DynArray<int> sizes;
};
ComponentInfo LabelComponents(Graph& g);
void ComponentInfoFree(ComponentInfo& c);

struct StrongGroups {
    int* group = nullptr;
    DynArray<int> sizes;
    int largest = 0;
};
StrongGroups Kosaraju(const Graph& g);
void GroupsFree(StrongGroups& groups);

struct Bridge {
    int from, to;
};

struct Cuts {
    DynArray<int> hubs;
    DynArray<Bridge> bridges;
};

// a connection counts once even when traffic can go both ways
Cuts Tarjan(const Graph& g);
void CutsFree(Cuts& cuts);
