#pragma once
#include "datasets/dataset.h"
#include "algorithms/routing/path.h"
#include <cstring>

// the first five nodes form a mesh, f is isolated, x can only reach y
inline void BuildGroundTruth(Graph& g) {
    const char* ids[] = {"A", "B", "C", "D", "E", "F", "G", "H", "X", "Y"};
    for (int i = 0; i < 10; ++i) GraphAddNode(g, ids[i], V3(static_cast<float>(i), 0, 0));
    GraphAddEdge(g, "A", "B", 1, true);
    GraphAddEdge(g, "A", "C", 4, true);
    GraphAddEdge(g, "B", "C", 2, true);
    GraphAddEdge(g, "B", "D", 5, true);
    GraphAddEdge(g, "C", "D", 1, true);
    GraphAddEdge(g, "D", "E", 3, true);
    GraphAddEdge(g, "G", "H", 7, true);
    GraphAddEdge(g, "X", "Y", 2, false);
}

inline std::string PathString(const Graph& g, const PathResult& p) {
    std::string s;
    for (int i = 0; i < p.length; ++i) s += g.nodes.data[p.nodes[i]]->id;
    return s;
}

inline bool Parse(const char* text, Graph& g, LoadReport& r) {
    return ParseDatasetText(text, std::strlen(text), g, r);
}
