#include "panels.h"

namespace ui {
void ForestPanel(AppState& s, float x) {
    const Forest& f = s.forest;
    bool prim = s.mode == Mode::Prim;
    Text(x, 38, prim ? "Prim" : "Kruskal", 21, ink, Medium);
    Caption(x, 77, "MINIMUM SPANNING FOREST");
    Text(x, 99, TextFormat("%.6g ms", f.weight), 27, mint, Mono);
    Row(x, 143, "Accepted links", TextFormat("%d", f.links.size));
    Row(x, 166, "Trees", TextFormat("%d", f.trees));
    Row(x, 189, "Run time", TextFormat("%.2f us", s.analysisUs));
    if (prim && s.graph.nodes.size)
        Row(x, 212, "Seed", TextFormat("%.18s", s.a ? s.a->id.c_str() : s.graph.nodes.data[0]->id.c_str()),
            gold);
    Text(x, 242, "Only two way links qualify.", 14, soft);
    Text(x, 263, prim ? "Click a node to change seed." : "Cheapest link first, skip cycles.", 14, soft);
    if (Button(x, 302, inner, TextFormat("Replay   %d / %d", VisibleLinks(s), f.links.size),
               prim ? "P" : "K"))
        AppSetMode(s, s.mode);
}
}
