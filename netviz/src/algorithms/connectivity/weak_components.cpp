#include "connectivity.h"
#include "data_structures/queue.h"

ComponentInfo LabelComponents(Graph& g) {
    ComponentInfo info;
    int nodeCount = g.nodes.size;

    for (int i = 0; i < nodeCount; ++i) {
        g.nodes.data[i]->component = -1;
    }
    if (nodeCount == 0) return info;

    IntQueue queue;
    IntQueueInit(queue, nodeCount);

    for (int startIndex = 0; startIndex < nodeCount; ++startIndex) {
        if (g.nodes.data[startIndex]->component >= 0) continue;

        int componentId = info.count;
        info.count++;
        int componentSize = 0;

        // reuse the buffer for each island
        queue.head = 0;
        queue.tail = 0;

        g.nodes.data[startIndex]->component = componentId;
        IntQueuePush(queue, startIndex);

        while (!IntQueueEmpty(queue)) {
            int currentIndex = IntQueuePop(queue);
            const Node* current = g.nodes.data[currentIndex];
            componentSize++;

            VisitNeighbors(*current, DIR_BOTH, [&](Node* next) {
                if (next->component >= 0) return;
                next->component = componentId;
                IntQueuePush(queue, next->index);
            });
        }

        DynArrayPush(info.sizes, componentSize);
        if (componentSize > info.largest) info.largest = componentSize;
    }

    IntQueueFree(queue);
    return info;
}

void ComponentInfoFree(ComponentInfo& c) {
    DynArrayFree(c.sizes);
    c.count = 0;
    c.largest = 0;
}
