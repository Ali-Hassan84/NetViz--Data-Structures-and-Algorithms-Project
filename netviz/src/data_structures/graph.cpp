#include "graph.h"
#include <cmath>
#include <algorithm>

void GraphInit(Graph& g, HashFn fn) {
    HashTableInit(g.table, 16, fn);
    g.nodes = DynArray<Node*>();
    g.arcCount = 0;
    g.center = V3(0, 0, 0);
    g.scale = 1.0f;
    g.geo = false;
    g.name.clear();
}

void GraphDestroy(Graph& g) {
    for (int i = 0; i < g.nodes.size; ++i) {
        NodeDestroy(g.nodes.data[i]);
    }
    DynArrayFree(g.nodes);
    HashTableDestroy(g.table);
    g.arcCount = 0;
}

void GraphClear(Graph& g) {
    HashFn hashFunction = g.table.hashFn;
    GraphDestroy(g);
    GraphInit(g, hashFunction);
}

Node* GraphAddNode(Graph& g, const std::string& id, Vec3 pos) {
    Node* node = NodeCreate(id, pos);

    // the new node is still ours if the id was taken
    if (!HashTableInsert(g.table, node)) {
        NodeDestroy(node);
        return nullptr;
    }

    node->index = g.nodes.size;
    DynArrayPush(g.nodes, node);
    return node;
}

Node* GraphFindNode(const Graph& g, const std::string& id) {
    return HashTableFind(g.table, id);
}

static int FindArcIndex(const Node* from, const Node* to) {
    for (int i = 0; i < from->out.size; ++i) {
        if (from->out.data[i].to == to) return i;
    }
    return -1;
}

const Edge* NodeFindArc(const Node* from, const Node* to) {
    int i = FindArcIndex(from, to);
    return i < 0 ? nullptr : &from->out.data[i];
}

static bool AddArc(Node* from, Node* to, double weight, bool undirectedLink, int existing, int capacityMbps) {
    if (existing >= 0) {
        Edge& edge = from->out.data[existing];
        if (weight < edge.weight) edge.weight = weight;
        edge.capacityMbps = std::max(edge.capacityMbps, capacityMbps);
        if (undirectedLink) edge.undirectedLink = true;
        return false;
    }

    DynArrayPush(from->out, Edge{to, weight, undirectedLink, capacityMbps});
    // keep reverse traversal in sync with the outgoing list
    DynArrayPush(to->in, from);
    return true;
}

static bool RemoveArc(Graph& g, Node* from, Node* to) {
    int arcIndex = FindArcIndex(from, to);
    if (arcIndex < 0) return false;

    // order can change when a neighbour disappears
    DynArraySwapRemove(from->out, arcIndex);

    for (int i = 0; i < to->in.size; ++i) {
        if (to->in.data[i] == from) {
            DynArraySwapRemove(to->in, i);
            break;
        }
    }

    g.arcCount--;
    return true;
}

EdgeStatus GraphAddEdgeNodes(Graph& g, Node* a, Node* b, double weight, bool undirected, int capacityMbps) {
    if (a == nullptr) return EDGE_MISSING_SOURCE;
    if (b == nullptr) return EDGE_MISSING_TARGET;
    if (a == b) return EDGE_SELF_LOOP;

    if (capacityMbps < 0) return EDGE_BAD_CAPACITY;
    if (weight < 0 || !std::isfinite(weight)) return EDGE_BAD_WEIGHT;

    int forward = FindArcIndex(a, b);
    if (forward >= 0 && a->out.data[forward].undirectedLink) undirected = true;

    // a two way link needs the same weight at both ends after a merge
    int reverse = -1;
    if (undirected) {
        reverse = FindArcIndex(b, a);
        if (forward >= 0) weight = std::min(weight, a->out.data[forward].weight);
        if (forward >= 0) capacityMbps = std::max(capacityMbps, a->out.data[forward].capacityMbps);
        if (reverse >= 0) capacityMbps = std::max(capacityMbps, b->out.data[reverse].capacityMbps);
        if (reverse >= 0) weight = std::min(weight, b->out.data[reverse].weight);
    }
    bool addedAnyArc = AddArc(a, b, weight, undirected, forward, capacityMbps);
    if (addedAnyArc) ++g.arcCount;
    if (undirected && AddArc(b, a, weight, true, reverse, capacityMbps)) {
        ++g.arcCount;
        addedAnyArc = true;
    }
    return addedAnyArc ? EDGE_ADDED : EDGE_MERGED;
}

EdgeStatus GraphAddEdge(Graph& g, const std::string& from, const std::string& to, double weight,
                        bool undirected, int capacityMbps) {
    Node* a = GraphFindNode(g, from);
    Node* b = GraphFindNode(g, to);
    return GraphAddEdgeNodes(g, a, b, weight, undirected, capacityMbps);
}

bool GraphRemoveEdge(Graph& g, const std::string& from, const std::string& to) {
    Node* a = GraphFindNode(g, from);
    Node* b = GraphFindNode(g, to);
    if (a == nullptr || b == nullptr) return false;

    const Edge* arc = NodeFindArc(a, b);
    if (arc == nullptr) return false;

    bool isUndirectedLink = arc->undirectedLink;
    RemoveArc(g, a, b);

    if (isUndirectedLink) RemoveArc(g, b, a);
    return true;
}

bool GraphRemoveNode(Graph& g, const std::string& id) {
    Node* node = GraphFindNode(g, id);
    if (node == nullptr) return false;

    // unlink neighbours before freeing the node they point to
    while (node->out.size > 0) {
        Node* target = node->out.data[node->out.size - 1].to;
        RemoveArc(g, node, target);
    }
    while (node->in.size > 0) {
        Node* source = node->in.data[node->in.size - 1];
        RemoveArc(g, source, node);
    }

    HashTableRemove(g.table, id);

    // move the last node into the gap and fix its index
    int hole = node->index;
    Node* lastNode = g.nodes.data[g.nodes.size - 1];
    g.nodes.data[hole] = lastNode;
    lastNode->index = hole;
    g.nodes.size--;

    NodeDestroy(node);
    return true;
}
