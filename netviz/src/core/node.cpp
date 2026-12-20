// node.cpp - creation and destruction of one network node.
#include "node.h"

Node* NodeCreate(const std::string& id, Vec3 pos) {
    Node* node = new Node();

    node->id = id;
    node->pos = pos;          // original coordinates from the dataset
    node->scene = pos;        // later adjusted by GraphFitScene / GraphUseGeoScene
    node->index = -1;         // filled in by GraphAddNode
    node->component = -1;     // filled in by LabelComponents

    return node;
}

void NodeDestroy(Node* node) {
    if (node == nullptr) return;

    // Free the two adjacency arrays, then the node record itself.
    DynArrayFree(node->out);
    DynArrayFree(node->in);
    delete node;
}
