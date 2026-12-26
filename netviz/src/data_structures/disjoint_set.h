#pragma once
#include <utility>

struct DisjointSet {
    int parent;
    int rank = 0;
};

// skip every other ancestor to shorten future searches
inline int FindRoot(DisjointSet* sets, int u) {
    while (sets[u].parent != u) {
        sets[u].parent = sets[sets[u].parent].parent;
        u = sets[u].parent;
    }
    return u;
}

// joining equal ranks is the only time the tree can grow taller
inline bool UnionSets(DisjointSet* sets, int u, int v) {
    u = FindRoot(sets, u);
    v = FindRoot(sets, v);
    if (u == v) return false;
    if (sets[u].rank < sets[v].rank) std::swap(u, v);
    sets[v].parent = u;
    if (sets[u].rank == sets[v].rank) ++sets[u].rank;
    return true;
}
