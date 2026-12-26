#include "app/app_state.h"
#include <cstdio>

static void PrintPath(const AppState& s, const char* name, const PathResult& path) {
    std::printf("  %s   ", name);
    if (!path.found) {
        std::puts("unreachable");
        return;
    }
    std::printf("%.6g ms   hops %d   ", path.totalWeight, path.length - 1);
    if (path.settled) std::printf("processed %d   ", path.settled);
    for (int i = 0; i < path.length; ++i)
        std::printf("%s%s", i ? " > " : "", s.graph.nodes.data[path.nodes[i]]->id.c_str());
    std::puts("");
}

static void PrintNetwork(AppState& s) {
    AppSetMode(s, Mode::Yen);
    for (int i = 0; i < s.alternatives.paths.size; ++i) {
        std::string label = "Yen rank " + std::to_string(i + 1);
        PrintPath(s, label.c_str(), s.alternatives.paths.data[i]);
    }
    if (s.alternatives.limited) std::puts("  Search budget reached. Showing confirmed ranks only.");
    AppSetMode(s, Mode::Flow);
    std::printf("  Edmonds Karp   %lld Mbps   augmentations %d   widest single route %.0f Mbps\n",
                s.flow.total, s.flow.augmentations, s.widest.totalWeight);
    std::printf("  Minimum cut   %lld Mbps\n", s.flow.cutCapacity);
    for (int i = 0; i < s.flow.cut.size; ++i) {
        auto e = s.flow.arcs.data[s.flow.cut.data[i]];
        std::printf("    %s > %s   %d Mbps\n", s.graph.nodes.data[e.from]->id.c_str(),
                    s.graph.nodes.data[e.to]->id.c_str(), e.capacity);
    }
    AppSetMode(s, Mode::Strong);
    std::printf("  Kosaraju   strong components %d   largest %d   same group %s\n", s.groups.sizes.size,
                s.groups.largest, s.groups.group[s.a->index] == s.groups.group[s.b->index] ? "yes" : "no");
}

int main(int argc, char** argv) {
    if (argc != 4 && argc != 5) {
        std::puts("usage: netviz_report file source target [offline_node]");
        return 1;
    }
    AppState s;
    AppInit(s);
    if (!AppLoadFile(s, argv[1])) {
        AppShutdown(s);
        return 1;
    }
    Node* a = IndexedFind(s.index, s.graph, argv[2]);
    Node* b = IndexedFind(s.index, s.graph, argv[3]);
    Node* outage = argc == 5 ? IndexedFind(s.index, s.graph, argv[4]) : nullptr;
    if (!a || !b || a == b || (argc == 5 && (!outage || outage == a || outage == b))) {
        std::puts("Use distinct node IDs present in the network.");
        AppShutdown(s);
        return 1;
    }
    AppSelectSource(s, a);
    AppSelectTarget(s, b);
    std::printf("\n%s   weak components %d\n", s.sourceLabel.c_str(), s.comps.count);
    PrintPath(s, "Dijkstra", s.path);
    PrintPath(s, "A*", s.astar);
    PrintPath(s, "BFS", s.fewest);
    PrintNetwork(s);
    for (Mode mode : {Mode::Kruskal, Mode::Prim}) {
        AppSetMode(s, mode);
        std::printf("  %s   %.6g ms   links %d   trees %d\n", mode == Mode::Prim ? "Prim" : "Kruskal",
                    s.forest.weight, s.forest.links.size, s.forest.trees);
    }
    AppSetMode(s, Mode::Tarjan);
    std::printf("  Critical hubs (%d)", s.cuts.hubs.size);
    for (int i = 0; i < s.cuts.hubs.size; ++i)
        std::printf("   %s", s.graph.nodes.data[s.cuts.hubs.data[i]]->id.c_str());
    std::printf("\n  Bridges (%d)", s.cuts.bridges.size);
    for (int i = 0; i < s.cuts.bridges.size; ++i) {
        auto link = s.cuts.bridges.data[i];
        std::printf("   %s / %s", s.graph.nodes.data[link.from]->id.c_str(),
                    s.graph.nodes.data[link.to]->id.c_str());
    }
    std::puts("");
    if (outage) {
        AppDisableNode(s, outage);
        std::printf("  With %s offline   weak components %d\n", argv[4], s.comps.count);
        PrintPath(s, "Dijkstra", s.path);
        PrintNetwork(s);
    }
    AppShutdown(s);
}
