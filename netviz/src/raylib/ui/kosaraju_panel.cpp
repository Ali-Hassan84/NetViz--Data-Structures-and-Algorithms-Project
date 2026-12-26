#include "panels.h"

namespace ui {
void StrongPanel(const AppState& s, float x) {
    Text(x, 38, "Kosaraju", 21, ink, Medium);
    Right(x + inner, 44, TextFormat("%.1f us", s.analysisUs), 12, soft);
    Caption(x, 77, "STRONG COMPONENTS");
    Text(x, 98, TextFormat("%d", s.groups.sizes.size), 26, mint, Mono);
    Row(x, 142, "Weak groups", TextFormat("%d", s.comps.count));
    Row(x, 166, "Largest SCC", TextFormat("%d nodes", s.groups.largest));
    Text(x, 206, "Nodes of the same group can", 14, soft);
    Text(x, 225, "reach each other both ways.", 14, soft);
    if (!s.a) {
        Text(x, 266, "Click a node to see its group.", 14, ink);
        return;
    }
    int a = s.groups.group[s.a->index];
    Row(x, 260, "A group",
        TextFormat("%d   (%d node%s)", a + 1, s.groups.sizes.data[a], s.groups.sizes.data[a] == 1 ? "" : "s"),
        GroupColor(a));
    if (s.b) {
        int b = s.groups.group[s.b->index];
        Row(x, 284, "B group",
            TextFormat("%d   (%d node%s)", b + 1, s.groups.sizes.data[b],
                       s.groups.sizes.data[b] == 1 ? "" : "s"),
            GroupColor(b));
        Text(x, 326, a == b ? "Mutually reachable" : "No round trip possible", 16, a == b ? mint : gold,
             Medium);
    }
}
}
