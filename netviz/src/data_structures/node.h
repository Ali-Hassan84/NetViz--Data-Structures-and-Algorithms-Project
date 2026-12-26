#pragma once
#include <string>
#include "dynamic_array.h"
#include "geometry/vec3.h"

struct Node;

inline constexpr int defaultCapacityMbps = 100;

struct Edge {
    Node* to;
    double weight;
    bool undirectedLink;
    int capacityMbps = defaultCapacityMbps;
};

struct Node {
    std::string id;
    bool router = false;
    Vec3 pos;
    Vec3 scene;
    int index;
    int component;
    DynArray<Edge> out;
    DynArray<Node*> in;
};

Node* NodeCreate(const std::string& id, Vec3 pos);
void NodeDestroy(Node* n);

enum Direction { DIR_OUT, DIR_IN, DIR_BOTH };

template <class Visit> inline void VisitNeighbors(const Node& node, Direction dir, Visit visit) {
    if (dir != DIR_IN)
        for (int i = 0; i < node.out.size; ++i) visit(node.out.data[i].to);
    if (dir != DIR_OUT)
        for (int i = 0; i < node.in.size; ++i) visit(node.in.data[i]);
}
