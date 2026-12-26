#include "weighted_search.h"
#include <algorithm>

namespace {
int CommonPrefix(const PathResult& a, const PathResult& b) {
    int i = 0;
    while (i < a.length && i < b.length && a.nodes[i] == b.nodes[i]) ++i;
    return i;
}

// only the best remaining k candidates can ever reach the answer
void Offer(DynArray<PathResult>& pending, PathResult path, int remaining) {
    int pos = 0;
    for (int i = 0; i < pending.size; ++i) {
        const auto& other = pending.data[i];
        if (other.length == path.length && CommonPrefix(other, path) == path.length) {
            PathFree(path);
            return;
        }
        if (other.totalWeight <= path.totalWeight) ++pos;
    }
    DynArrayPush(pending, path);
    for (int j = pending.size - 1; j > pos; --j) pending.data[j] = pending.data[j - 1];
    pending.data[pos] = path;
    if (pending.size > remaining) PathFree(pending.data[--pending.size]);
}
}

Alternatives Yen(const Graph& g, const Node* src, const Node* dst, int k, long long workBudget) {
    Alternatives result;
    if (k <= 0) return result;
    PathResult first = DijkstraShortestPath(g, src, dst);
    if (!first.found) return result;
    DynArrayPush(result.paths, first);
    if (k == 1 || src == dst) return result;

    const int n = g.nodes.size;
    auto blocked = new bool[n]();
    auto exits = new bool[n]();
    DynArray<PathResult> pending;
    long long work = 0;
    while (result.paths.size < k) {
        const auto& last = result.paths.data[result.paths.size - 1];
        auto shared = new int[result.paths.size];
        for (int j = 0; j < result.paths.size; ++j) shared[j] = CommonPrefix(last, result.paths.data[j]);
        double rootCost = 0;
        std::fill_n(blocked, n, false);
        for (int i = 0; i + 1 < last.length; ++i) {
            const Node* spur = g.nodes.data[last.nodes[i]];
            // exclude the next hop of every accepted path sharing this prefix
            for (int j = 0; j < result.paths.size; ++j)
                if (shared[j] > i) exits[result.paths.data[j].nodes[i + 1]] = true;
            bool canBranch = false;
            for (int j = 0; j < spur->out.size; ++j) {
                int v = spur->out.data[j].to->index;
                if (!blocked[v] && !exits[v]) {
                    canBranch = true;
                    break;
                }
            }
            if (canBranch) {
                work += n + g.arcCount;
                if (workBudget > 0 && work > workBudget) {
                    result.limited = true;
                    break;
                }
                PathResult tail = SearchPath(g, spur, dst, 0, blocked, exits);
                if (tail.found) {
                    PathResult candidate;
                    candidate.found = true;
                    candidate.length = i + tail.length;
                    candidate.totalWeight = rootCost + tail.totalWeight;
                    candidate.nodes = static_cast<int*>(std::malloc(sizeof(int) * candidate.length));
                    std::copy_n(last.nodes, i, candidate.nodes);
                    std::copy_n(tail.nodes, tail.length, candidate.nodes + i);
                    Offer(pending, candidate, k - result.paths.size);
                }
                PathFree(tail);
            }
            for (int j = 0; j < result.paths.size; ++j)
                if (shared[j] > i) exits[result.paths.data[j].nodes[i + 1]] = false;
            // keep the next spur from looping back through the prefix
            blocked[spur->index] = true;
            rootCost += NodeFindArc(spur, g.nodes.data[last.nodes[i + 1]])->weight;
        }
        delete[] shared;
        if (result.limited || !pending.size) break;
        DynArrayPush(result.paths, pending.data[0]);
        for (int j = 1; j < pending.size; ++j) pending.data[j - 1] = pending.data[j];
        --pending.size;
    }
    for (int i = 0; i < pending.size; ++i) PathFree(pending.data[i]);
    DynArrayFree(pending);
    delete[] blocked;
    delete[] exits;
    return result;
}

void AlternativesFree(Alternatives& routes) {
    for (int i = 0; i < routes.paths.size; ++i) PathFree(routes.paths.data[i]);
    DynArrayFree(routes.paths);
    routes.limited = false;
}
