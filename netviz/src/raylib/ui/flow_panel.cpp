#include "panels.h"
#include <algorithm>

namespace ui {
void FlowPanel(AppState& s, float x) {
    Text(x, 38, "Edmonds Karp", 21, ink, Medium);
    if (NeedsPair(s, x)) return;
    const auto& flow = s.flow;
    Caption(x, 77, "MAXIMUM FLOW");
    Text(x, 96, TextFormat("%lld Mbps", flow.total), 25, mint, Mono);
    Row(x, 134, "Min cut", TextFormat("%lld Mbps", flow.cutCapacity), red);
    Row(x, 156, "Widest path", TextFormat("%.0f Mbps", s.widest.totalWeight), gold);
    Row(x, 178, "Augmentations", TextFormat("%d", flow.augmentations));
    if (Button(x, 205, inner, s.showWidest ? "Show flow and cut" : "Show widest path", "Space", s.showWidest,
               gold))
        s.showWidest = !s.showWidest;
    if (s.showWidest) {
        Caption(x, 258, "BEST SINGLE ROUTE");
        if (s.widest.found)
            PathText(s, s.widest, x);
        else
            Text(x, 289, "No usable capacity.", 14, red);
        return;
    }
    Caption(x, 249, TextFormat("CUT LINKS  %d", flow.cut.size));
    Right(x + inner, 249, "Mbps", 12, soft);
    if (!flow.cut.size) Text(x, 276, "No connecting links.", 14, soft);
    for (int i = 2 * s.cutPage; i < std::min(flow.cut.size, 2 * s.cutPage + 2); ++i) {
        const FlowArc& e = flow.arcs.data[flow.cut.data[i]];
        float y = 272 + 23 * (i % 2);
        Text(x, y,
             TextFormat("%.9s > %.9s", s.graph.nodes.data[e.from]->id.c_str(),
                        s.graph.nodes.data[e.to]->id.c_str()),
             13, red, Mono);
        Right(x + inner, y, TextFormat("%d", e.capacity), 13, ink);
    }
    if (flow.cut.size > 2) {
        int pages = (flow.cut.size + 1) / 2;
        if (Button(x, 323, 98, "Next", TextFormat("%d/%d", s.cutPage + 1, pages)))
            s.cutPage = (s.cutPage + 1) % pages;
    } else if (flow.cut.size)
        Text(x, 332, "Flow / capacity", 13, soft);
    if (flow.cut.size && Button(x + 104, 323, 110, "Simulate cut", "", true, red)) AppSimulateCut(s);
}
}
