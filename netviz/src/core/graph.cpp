#include "graph.h"
#include <cmath>

// -----------------------------------------------------------------------------
// Lifecycle
// -----------------------------------------------------------------------------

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
    // The caller may have chosen a custom hash function, so keep it.
    HashFn hashFunction = g.table.hashFn;
    GraphDestroy(g);
    GraphInit(g, hashFunction);
}

// -----------------------------------------------------------------------------
// Nodes
// -----------------------------------------------------------------------------

Node* GraphAddNode(Graph& g, const std::string& id, Vec3 pos) {
    Node* node = NodeCreate(id, pos);

    // The hash table rejects duplicate IDs. If that happens, this new node is
    // not part of the graph, so free it immediately.
    if (!HashTableInsert(g.table, node)) {
        NodeDestroy(node);
        return nullptr;
    }

    // node->index is its position in the dense node array.
    node->index = g.nodes.size;
    DynArrayPush(g.nodes, node);
    return node;
}

Node* GraphFindNode(const Graph& g, const std::string& id) {
    return HashTableFind(g.table, id);
}

const Edge* NodeFindArc(const Node* from, const Node* to) {
    for (int i = 0; i < from->out.size; ++i) {
        if (from->out.data[i].to == to) {
            return &from->out.data[i];
        }
    }
    return nullptr;
}

// -----------------------------------------------------------------------------
// Arcs (one direction of a connection)
// -----------------------------------------------------------------------------

// Return the position of the arc from -> to in from->out, or -1 if missing.
static int FindArcIndex(const Node* from, const Node* to) {
    for (int i = 0; i < from->out.size; ++i) {
        if (from->out.data[i].to == to) return i;
    }
    return -1;
}

// Add one arc from -> to.
// Returns true if it was new, or false if it already existed. When the arc
// already exists, the smaller weight wins and the link stays undirected if
// either copy was undirected.
static bool AddArc(Node* from, Node* to, double weight, bool undirectedLink) {
    int existing = FindArcIndex(from, to);

    if (existing >= 0) {
        Edge& edge = from->out.data[existing];
        if (weight < edge.weight) edge.weight = weight;
        if (undirectedLink) edge.undirectedLink = true;
        return false;
    }

    Edge edge;
    edge.to = to;
    edge.weight = weight;
    edge.undirectedLink = undirectedLink;

    // Keep both directions of the graph's view in sync:
    //   from->out lists arcs leaving "from"
    //   to->in   lists nodes with an arc entering "to"
    DynArrayPush(from->out, edge);
    DynArrayPush(to->in, from);
    return true;
}

// Remove one arc from -> to and keep to->in in sync.
// Returns true if the arc existed.
static bool RemoveArc(Graph& g, Node* from, Node* to) {
    int arcIndex = FindArcIndex(from, to);
    if (arcIndex < 0) return false;

    // Swap-remove is O(1); arc order does not matter for the algorithms.
    DynArraySwapRemove(from->out, arcIndex);

    // Remove "from" from to->in.
    for (int i = 0; i < to->in.size; ++i) {
        if (to->in.data[i] == from) {
            DynArraySwapRemove(to->in, i);
            break;
        }
    }

    g.arcCount--;
    return true;
}

EdgeStatus GraphAddEdgeNodes(Graph& g, Node* a, Node* b, double weight, bool undirected) {
    if (a == nullptr) return EDGE_MISSING_SOURCE;
    if (b == nullptr) return EDGE_MISSING_TARGET;
    if (a == b) return EDGE_SELF_LOOP;

    // This condition is also false for NaN, so it rejects NaN as well as
    // negative numbers and positive/negative infinity.
    if (!(weight >= 0.0) || std::isinf(weight)) return EDGE_BAD_WEIGHT;

    bool addedAnyArc = AddArc(a, b, weight, undirected);
    if (addedAnyArc) g.arcCount++;

    // An undirected link is stored as two directed arcs. Drawing code knows
    // they are one link because both have undirectedLink = true.
    if (undirected) {
        bool addedReverse = AddArc(b, a, weight, true);
        if (addedReverse) g.arcCount++;
        if (addedReverse) addedAnyArc = true;
    }

    return addedAnyArc ? EDGE_ADDED : EDGE_MERGED;
}

EdgeStatus GraphAddEdge(Graph& g, const std::string& from, const std::string& to,
                        double weight, bool undirected) {
    Node* a = GraphFindNode(g, from);
    Node* b = GraphFindNode(g, to);
    return GraphAddEdgeNodes(g, a, b, weight, undirected);
}

bool GraphRemoveEdge(Graph& g, const std::string& from, const std::string& to) {
    Node* a = GraphFindNode(g, from);
    Node* b = GraphFindNode(g, to);
    if (a == nullptr || b == nullptr) return false;

    const Edge* arc = NodeFindArc(a, b);
    if (arc == nullptr) return false;

    bool isUndirectedLink = arc->undirectedLink;
    RemoveArc(g, a, b);

    // An undirected link has a matching reverse arc, so remove both.
    if (isUndirectedLink) RemoveArc(g, b, a);
    return true;
}

bool GraphRemoveNode(Graph& g, const std::string& id) {
    Node* node = GraphFindNode(g, id);
    if (node == nullptr) return false;

    // Remove every arc touching this node, including its reverse-adjacency
    // entries in neighbouring nodes. The loops run until no arcs remain.
    while (node->out.size > 0) {
        Node* target = node->out.data[node->out.size - 1].to;
        RemoveArc(g, node, target);
    }
    while (node->in.size > 0) {
        Node* source = node->in.data[node->in.size - 1];
        RemoveArc(g, source, node);
    }

    HashTableRemove(g.table, id);

    // Remove the node from the dense array without shifting every later node:
    // move the last node into this hole, then shrink the array by one.
    int hole = node->index;
    Node* lastNode = g.nodes.data[g.nodes.size - 1];
    g.nodes.data[hole] = lastNode;
    lastNode->index = hole;
    g.nodes.size--;

    NodeDestroy(node);
    return true;
}

// -----------------------------------------------------------------------------
// Scene coordinates
// -----------------------------------------------------------------------------

// Scale and centre raw dataset coordinates so every node fits inside a sphere
// of radius 100 around the origin. The renderer and picking use node->scene;
// the original file values stay untouched in node->pos.
void GraphFitScene(Graph& g) {
    if (g.nodes.size == 0) {
        g.center = V3(0, 0, 0);
        g.scale = 1.0f;
        return;
    }

    // Step 1: find the bounding box and its centre.
    Vec3 low = g.nodes.data[0]->pos;
    Vec3 high = low;

    for (int i = 1; i < g.nodes.size; ++i) {
        Vec3 p = g.nodes.data[i]->pos;
        if (p.x < low.x)  low.x = p.x;
        if (p.x > high.x) high.x = p.x;
        if (p.y < low.y)  low.y = p.y;
        if (p.y > high.y) high.y = p.y;
        if (p.z < low.z)  low.z = p.z;
        if (p.z > high.z) high.z = p.z;
    }

    g.center = V3((low.x + high.x) * 0.5f,
                  (low.y + high.y) * 0.5f,
                  (low.z + high.z) * 0.5f);

    // Step 2: find the farthest node from the centre.
    float radius = 0.0f;
    for (int i = 0; i < g.nodes.size; ++i) {
        float distance = V3Dist(g.nodes.data[i]->pos, g.center);
        if (distance > radius) radius = distance;
    }

    // Step 3: one scale factor for every node maps that farthest distance to 100.
    g.scale = (radius > 1e-9f) ? (100.0f / radius) : 1.0f;

    for (int i = 0; i < g.nodes.size; ++i) {
        Node* node = g.nodes.data[i];
        node->scene = V3Scale(V3Sub(node->pos, g.center), g.scale);
    }
}

void GraphUseGeoScene(Graph& g) {
    // Geographic coordinates were already converted to points on a radius-100
    // sphere while parsing, so no extra fitting is needed.
    g.center = V3(0, 0, 0);
    g.scale = 1.0f;
    g.geo = true;
    for (int i = 0; i < g.nodes.size; ++i) {
        g.nodes.data[i]->scene = g.nodes.data[i]->pos;
    }
}
