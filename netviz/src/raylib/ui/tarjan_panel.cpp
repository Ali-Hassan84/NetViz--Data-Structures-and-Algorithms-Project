#include "panels.h"
#include <algorithm>

namespace ui {
void CriticalPanel(AppState& s, float x) {
    const auto& cuts = s.cuts;
    Text(x, 38, "Tarjan DFS", 21, ink, Medium);
    Right(x + inner, 44, TextFormat("%.1f us", s.analysisUs), 12, soft);
    Text(x, 76, "Direction ignored for cuts", 14, soft);
    Row(x, 105, "Critical hubs", TextFormat("%d", cuts.hubs.size), red);
    Row(x, 128, "Bridge links", TextFormat("%d", cuts.bridges.size), red);
    Caption(x, 166, "CLICK TO INSPECT");
    int count = cuts.hubs.size + cuts.bridges.size;
    if (!count) Text(x, 193, "No critical hubs or bridges.", 14, mint);
    for (int i = s.cutPage * 4; i < std::min(count, s.cutPage * 4 + 4); ++i) {
        float y = 188 + (i % 4) * 34;
        if (i < cuts.hubs.size) {
            Node* hub = s.graph.nodes.data[cuts.hubs.data[i]];
            if (Button(x, y, inner, TextFormat("%.18s", hub->id.c_str()), "HUB", true, red)) {
                AppSelectSource(s, hub);
                if (s.graph.geo) AppFocus(s, hub);
            }
        } else {
            auto link = cuts.bridges.data[i - cuts.hubs.size];
            Node* a = s.graph.nodes.data[link.from];
            Node* b = s.graph.nodes.data[link.to];
            if (Button(x, y, inner, TextFormat("%.10s / %.10s", a->id.c_str(), b->id.c_str()))) {
                AppSelectSource(s, a);
                AppSelectTarget(s, b);
                if (s.graph.geo) AppFocus(s, a);
            }
        }
    }
    if (count > 4) {
        int pages = (count + 3) / 4;
        if (Button(x, 326, inner, "Next page", TextFormat("%d / %d", s.cutPage + 1, pages)))
            s.cutPage = (s.cutPage + 1) % pages;
    }
}
}
