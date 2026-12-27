#include "panels.h"

namespace ui {
void Controls(AppState& s) {
    Panel(margin, margin, width, sideHeight);
    float x = left;
    DrawLineEx({x + 4, 46}, {x + 16, 34}, 2, mint);
    DrawLineEx({x + 4, 46}, {x + 22, 51}, 2, mint);
    DrawLineEx({x + 16, 34}, {x + 22, 51}, 2, mint);
    for (Vector2 p : {Vector2{x + 4, 46}, {x + 16, 34}, {x + 22, 51}}) DrawCircleV(p, 3.5f, mint);
    Text(x + 34, 30, "NetViz", 24, ink, Medium);
    Right(x + inner, 38, "NETWORK LAB", 12, mint);
    Caption(x, 69, "SCENARIOS");
    for (int i = 0; i < 3; ++i) {
        const Example& e = examples[i];
        if (Button(x, 89 + i * 33, inner, e.title, TextFormat("F%d", i + 2), s.report.path == e.path))
            AppExample(s, i);
    }
    bool synthetic = s.synthNodes == kDemoSyntheticNodes && s.synthSeed == kDemoSyntheticSeed;
    if (Button(x, 188, inner, "100K synthetic", "F6", synthetic)) AppSyntheticExample(s);
    Caption(x, 233, "ANALYSIS");
    auto mode = [&](Mode m, float y, const char* title, const char* key) {
        if (Button(x, y, inner, title, key, s.mode == m, m == Mode::Tarjan ? red : mint)) AppSetMode(s, m);
    };
    mode(Mode::Route, 253, "Compare routes", "V");
    mode(Mode::Yen, 286, "Yen alternatives", "Y");
    mode(Mode::Flow, 319, "Max flow / min cut", "E");
    mode(Mode::Strong, 352, "Kosaraju SCC", "S");
    mode(Mode::Tarjan, 385, "Tarjan cuts", "J");
    if (Button(x, 418, 104, "Kruskal", "K", s.mode == Mode::Kruskal)) AppSetMode(s, Mode::Kruskal);
    if (Button(x + 110, 418, 104, "Prim", "P", s.mode == Mode::Prim)) AppSetMode(s, Mode::Prim);
    Caption(x, 463, "OUTAGE SIMULATOR");
    if (Button(x, 483, inner, "Disable source", "X")) {
        if (s.a)
            AppDeleteSelected(s);
        else
            AppSetStatus(s, "Select a source first");
    }
    if (Button(x, 516, inner, "Cut link A / B", "B")) AppCutLink(s);
    if (Button(x, 549, inner, "Restore network", "R", s.changes > 0)) AppReload(s);
    Text(x, 595, "Alt + click to disable any node", 14, soft);
}
}
