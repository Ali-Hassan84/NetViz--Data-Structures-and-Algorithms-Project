#include "panels.h"

namespace ui {
void RoutePanel(AppState& s, float x) {
    Text(x, 38, "Route comparison", 21, ink, Medium);
    if (NeedsPair(s, x)) return;
    Caption(x, 77, "METHOD");
    Right(x + 147, 77, "MS", 12, soft);
    Right(x + inner, 77, "HOPS", 12, soft);
    const char* names[] = {"Dijkstra", "A*", "BFS"};
    const PathResult* paths[] = {&s.path, &s.astar, &s.fewest};
    double us[] = {s.m.dijkstraUs, s.m.astarUs, s.m.fewestUs};
    for (int i = 0; i < 3; ++i) {
        const PathResult& p = *paths[i];
        float y = 96 + i * 35;
        bool on = int(s.route) == i;
        if (Button(x, y, inner, names[i], "", on)) s.route = Route(i);
        if (p.found) {
            Right(x + 147, y + 8, TextFormat("%.5g", p.totalWeight), 14, on ? mint : ink);
            Right(x + inner - 10, y + 8, TextFormat("%d", p.length - 1), 14, on ? mint : ink);
        } else
            Right(x + inner - 10, y + 8, "no route", 13, red);
    }
    const PathResult& active = ActivePath(s);
    int i = int(s.route);
    Row(x, 213, "Processed", TextFormat("%d nodes", paths[i]->settled));
    Row(x, 236, "Search time", TextFormat("%.2f us", us[i]));
    if (!active.found) {
        Text(x, 281, "No directed path from A to B.", 14, red);
        return;
    }
    Caption(x, 275, "SELECTED PATH");
    if (s.graph.geo) {
        double km = 0;
        for (int j = 1; j < active.length; ++j)
            km += SurfaceKm(s.graph.nodes.data[active.nodes[j - 1]]->pos,
                            s.graph.nodes.data[active.nodes[j]]->pos);
        Right(x + inner, 275, TextFormat("%.0f km", km), 12, soft);
    }
    PathText(s, active, x);
}
}
