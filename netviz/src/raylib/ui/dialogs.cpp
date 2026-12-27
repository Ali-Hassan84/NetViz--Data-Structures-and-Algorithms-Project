#include "panels.h"
#include <algorithm>

namespace ui {
void Overlay(const AppState& s, float sw, float sh) {
    float x = (sw - 560) / 2, y = (sh - 474) / 2;
    DrawRectangle(0, 0, sw, sh, Color{2, 7, 14, 185});
    Panel(x, y, 560, 474);
    x += 24;
    y += 20;
    Text(x, y,
         s.showHelp        ? "Controls"
         : s.showNeighbors ? "Source neighbours"
                           : "Dataset report",
         22, ink, Medium);
    Right(x + 512, y + 5, "Esc to close", 13, soft);
    y += 46;
    if (s.showHelp) {
        const char* help[][2] = {{"Click / Shift + click", "Select source A / route target B"},
                                 {"/ then Tab", "Search node IDs and switch A or B"},
                                 {"Drag / right drag", "Orbit / pan the view"},
                                 {"Scroll / F / Home", "Zoom / focus A / reset view"},
                                 {"F2 / F3 / F4 / F6", "Global / campus / hospital / 100K nodes"},
                                 {"V / K / P / J", "Routes / Kruskal / Prim / Tarjan"},
                                 {"Y / E / S", "Yen / max flow and min cut / Kosaraju"},
                                 {"Space", "Cycle routes or toggle the widest path"},
                                 {"Up / Down / D", "Change hop radius / BFS direction"},
                                 {"M / W / T", "Device models / link weights / labels"},
                                 {"G / C", "Earth / component colours"},
                                 {"X / Alt + click", "Disable A / disable another node"},
                                 {"B / R", "Cut direct A and B link / reload file"},
                                 {"N / L", "Neighbours / load and hash statistics"},
                                 {"Esc / H", "Clear selection / toggle this panel"},
                                 {"Drop file", "Open a network text file"}};
        for (auto& row : help) {
            Text(x, y, row[0], 14, mint, Mono);
            Text(x + 192, y, row[1], 15);
            y += 24;
        }
    } else if (s.showNeighbors && s.a) {
        const Node& a = *s.a;
        Text(x, y, TextFormat("%.22s   %d distinct neighbours", a.id.c_str(), AppDistinctNeighbors(&a)), 15,
             mint);
        y += 28;
        Text(x, y, TextFormat("%d outgoing links, showing up to 12", a.out.size), 14, soft);
        Right(x + 512, y, TextFormat("BFS %.2f us", s.m.bfsUs), 13, mint);
        for (int i = 0; i < std::min(a.out.size, 12); ++i) {
            const Edge& e = a.out.data[i];
            y += 26;
            Text(x, y, TextFormat("%.24s", e.to->id.c_str()), 14, ink, Mono);
            Right(x + 512, y,
                  TextFormat("%s   %.4g ms   %d Mbps", e.undirectedLink ? "both ways" : "out", e.weight,
                             e.capacityMbps),
                  14, mint);
        }
    } else {
        const auto& t = s.tableStats;
        const auto& r = s.report;
        Text(x, y, TextFormat("%.54s", s.sourceLabel.c_str()), 16, mint);
        Text(x, y + 30,
             TextFormat("%d loaded nodes   %d links   %.2f ms", r.nodesLoaded, r.edgesLoaded, r.loadMs), 14);
        Text(x, y + 60,
             TextFormat("%zu buckets   %.3f load   %zu resizes", t.capacity, t.loadFactor, t.resizeCount),
             14);
        Text(x, y + 90, TextFormat("%zu peak chain   %.2f probes per hit", t.maxChain, t.avgProbesHit), 14);
        if (s.m.hasPick) Right(x + 510, y + 30, TextFormat("Pick %.1f us", s.m.pickUs), 12, soft);
        if (s.m.hasLookup)
            Text(x, y + 120,
                 TextFormat("Lookup %.1f ns   scan %.1f ns   %d probes", s.m.lookupNs, s.m.scanNs,
                            s.m.lookupProbes),
                 14);
        Text(x, y + 150,
             TextFormat("%d warnings   %d automatic positions", LoadReportWarningCount(r), r.autoPlaced), 15,
             gold);
        Text(x, y + 178,
             TextFormat("Trie nodes %d    Bloom filter %zu bits", s.index.trie.nodes.size,
                        s.index.bloom.bitCount),
             14, mint);
        for (int i = 0; i < std::min(8, r.messages.size); ++i)
            Text(x, y + 208 + i * 23,
                 TextFormat("%d   %.58s", r.messages.data[i].line, r.messages.data[i].text), 13, soft, Mono);
    }
}

void Search(const SearchBox& b, float sw) {
    float x = (sw - 462) / 2;
    Panel(x, 18, 462, 115 + 28 * b.suggestionCount);
    Caption(x + 16, 34, b.slot ? "TARGET B" : "SOURCE A");
    Right(x + 445, 34, "Tab switches endpoint", 12, soft);
    Text(x + 16, 59, b.len ? TextFormat("%.43s|", b.text + std::max(0, b.len - 43)) : "Type a node name", 16,
         mint, Mono);
    if (b.len) {
        Caption(x + 16, 89, b.prefix ? "TRIE PREFIX" : b.suggestionCount ? "SUBSTRING" : "NO SUGGESTIONS");
        Right(x + 445, 89, b.possible ? "Bloom: possible ID" : "Bloom: no exact ID", 12,
              b.possible ? mint : soft);
    } else
        Caption(x + 16, 89, "PREFIX SEARCH    ENTER TO SELECT");
    for (int i = 0; i < b.suggestionCount; ++i)
        Text(x + 16, 114 + 28 * i, TextFormat("%.45s", b.suggestions[i]->id.c_str()), 15,
             i == b.highlighted ? gold : soft, Mono);
}
}
