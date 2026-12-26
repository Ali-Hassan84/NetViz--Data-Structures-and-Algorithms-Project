#include "panels.h"

namespace ui {
void PathText(const AppState& s, const PathResult& active, float x) {
    float tx = x, y = 296;
    for (int j = 0; j < active.length; ++j) {
        const char* id = s.graph.nodes.data[active.nodes[j]]->id.c_str();
        const char* token = TextFormat("%.18s%s", id, j + 1 == active.length ? "" : " >");
        float w = Measure(token, 13, Mono);
        if (tx + w > x + inner) {
            tx = x;
            y += 17;
        }
        if (y > 330) {
            Text(x, 347, "...", 12, soft);
            break;
        }
        Text(tx, y, token, 13, mint, Mono);
        tx += w + 6;
    }
}

bool NeedsPair(const AppState& s, float x) {
    if (s.a && s.b) return false;
    Text(x, 81, "Click a source, then hold Shift", 14, soft);
    Text(x, 102, "and click a destination.", 14, soft);
    Text(x, 143, "Press / to search by name.", 14, ink);
    Text(x, 164, "Tab switches between A and B.", 14, soft);
    return true;
}

void Inspector(AppState& s, float sw) {
    float x = sw - margin - width;
    Panel(x, margin, width, sideHeight);
    x += 16;
    if (s.mode == Mode::Route)
        RoutePanel(s, x);
    else if (s.mode == Mode::Yen)
        YenPanel(s, x);
    else if (s.mode == Mode::Flow)
        FlowPanel(s, x);
    else if (s.mode == Mode::Strong)
        StrongPanel(s, x);
    else if (s.mode == Mode::Tarjan)
        CriticalPanel(s, x);
    else
        ForestPanel(s, x);
    DrawLine(x, 366, x + inner, 366, edge);
    Caption(x, 382, "SELECTION");
    Row(x, 406, "Source A", s.a ? TextFormat("%.16s", s.a->id.c_str()) : "Click", gold);
    Row(x, 429, "Target B", s.b ? TextFormat("%.16s", s.b->id.c_str()) : "Shift + click", violet);
    if (!s.a) {
        Text(x, 476, "Select a node to inspect its", 14, soft);
        Text(x, 497, "degree and neighbourhood.", 14, soft);
        return;
    }
    Row(x, 459, s.a->router ? "Router" : "Server", TextFormat("%d out / %d in", s.a->out.size, s.a->in.size));
    const char* dir = s.dir == DIR_BOTH ? "both" : s.dir == DIR_IN ? "in" : "out";
    Row(x, 483, TextFormat("BFS   k %d   %s", s.k, dir), TextFormat("%d nodes", s.khop.count));
    if (Button(x, 520, inner, "Inspect neighbours", "N")) s.showNeighbors = true;
}
}
