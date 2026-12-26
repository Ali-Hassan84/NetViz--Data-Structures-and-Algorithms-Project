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
    Caption(x, 200, "ANALYSIS");
    auto mode = [&](Mode m, float y, const char* title, const char* key) {
        if (Button(x, y, inner, title, key, s.mode == m, m == Mode::Tarjan ? red : mint)) AppSetMode(s, m);
    };
    mode(Mode::Route, 220, "Compare routes", "V");
    mode(Mode::Yen, 253, "Yen alternatives", "Y");
    mode(Mode::Flow, 286, "Max flow / min cut", "E");
    mode(Mode::Strong, 319, "Kosaraju SCC", "S");
    mode(Mode::Tarjan, 352, "Tarjan cuts", "J");
    if (Button(x, 385, 104, "Kruskal", "K", s.mode == Mode::Kruskal)) AppSetMode(s, Mode::Kruskal);
    if (Button(x + 110, 385, 104, "Prim", "P", s.mode == Mode::Prim)) AppSetMode(s, Mode::Prim);
    Caption(x, 430, "OUTAGE SIMULATOR");
    if (Button(x, 450, inner, "Disable source", "X")) {
        if (s.a)
            AppDeleteSelected(s);
        else
            AppSetStatus(s, "Select a source first");
    }
    if (Button(x, 483, inner, "Cut link A / B", "B")) AppCutLink(s);
    if (Button(x, 516, inner, "Restore network", "R", s.changes > 0)) AppReload(s);
    Text(x, 562, "Alt + click to disable any node", 14, soft);
}
}
