#include "panels.h"

namespace ui {
void YenPanel(AppState& s, float x) {
    Text(x, 38, "Yen routes", 21, ink, Medium);
    if (NeedsPair(s, x)) return;
    if (Button(x + 113, 30, 101, TextFormat("K = %d", s.routeCount), "Next")) {
        s.routeCount = s.routeCount % 5 + 1;
        AppSetMode(s, s.mode);
    }
    const auto& paths = s.alternatives.paths;
    Caption(x, 76, "RANK");
    Right(x + 148, 76, "MS", 12, soft);
    Right(x + inner, 76, "HOPS", 12, soft);
    if (!paths.size) Text(x, 105, "No directed path from A to B.", 14, red);
    for (int i = 0; i < paths.size; ++i) {
        const auto& p = paths.data[i];
        float y = 96 + i * 33;
        if (Button(x, y, inner, TextFormat("Route %d", i + 1), "", s.rank == i)) s.rank = i;
        Right(x + 148, y + 8, TextFormat("%.5g", p.totalWeight), 14, i == s.rank ? mint : ink);
        Right(x + inner - 10, y + 8, TextFormat("%d", p.length - 1), 14, i == s.rank ? mint : ink);
    }
    if (s.alternatives.limited)
        Text(x, 266, "Budget reached. Partial list.", 14, gold);
    else if (paths.size)
        Caption(x, 269, TextFormat("%d FOUND   SPACE TO CYCLE", paths.size));
    if (paths.size) PathText(s, ActivePath(s), x);
}
}
