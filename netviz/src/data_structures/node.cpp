#include "node.h"

Node* NodeCreate(const std::string& id, Vec3 pos) {
    Node* node = new Node();

    node->id = id;
    node->pos = pos;
    node->scene = pos;
    node->index = -1;
    node->component = -1;

    return node;
}

void NodeDestroy(Node* node) {
    if (node == nullptr) return;

    DynArrayFree(node->out);
    DynArrayFree(node->in);
    delete node;
}
