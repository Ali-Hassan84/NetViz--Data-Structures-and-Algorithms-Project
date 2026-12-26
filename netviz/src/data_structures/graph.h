#pragma once
#include <string>
#include "dynamic_array.h"
#include "hash_table.h"
#include "node.h"

struct Graph {
    HashTable table;
    // each node stores its slot here for fast array lookups
    DynArray<Node*> nodes;
    long long arcCount = 0;
    Vec3 center;
    float scale = 1.0f;
    bool geo = false;
    std::string name;
};

enum EdgeStatus {
    EDGE_ADDED,
    EDGE_MERGED,
    EDGE_SELF_LOOP,
    EDGE_MISSING_SOURCE,
    EDGE_MISSING_TARGET,
    EDGE_BAD_CAPACITY,
    EDGE_BAD_WEIGHT
};

void GraphInit(Graph& g, HashFn fn = HashFnv1a);
void GraphDestroy(Graph& g);
void GraphClear(Graph& g);

Node* GraphAddNode(Graph& g, const std::string& id, Vec3 pos);
Node* GraphFindNode(const Graph& g, const std::string& id);

EdgeStatus GraphAddEdgeNodes(Graph& g, Node* a, Node* b, double weight, bool undirected,
                             int capacityMbps = defaultCapacityMbps);
EdgeStatus GraphAddEdge(Graph& g, const std::string& from, const std::string& to, double weight,
                        bool undirected, int capacityMbps = defaultCapacityMbps);

const Edge* NodeFindArc(const Node* from, const Node* to);
bool GraphRemoveEdge(Graph& g, const std::string& from, const std::string& to);
bool GraphRemoveNode(Graph& g, const std::string& id);
