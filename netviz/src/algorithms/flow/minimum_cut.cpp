#include "flow.h"

// the last bfs marks every vertex still reachable from the source
void FindMinimumCut(FlowResult& result) {
    result.cut.size = 0;
    result.cutCapacity = 0;
    for (int i = 0; i < result.arcs.size; ++i) {
        FlowArc& arc = result.arcs.data[i];
        arc.cut = result.sourceSide[arc.from] && !result.sourceSide[arc.to];
        if (arc.cut) {
            result.cutCapacity += arc.capacity;
            DynArrayPush(result.cut, i);
        }
    }
}
