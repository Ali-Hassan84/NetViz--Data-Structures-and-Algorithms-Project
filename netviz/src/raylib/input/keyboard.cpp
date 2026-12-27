#include "input.h"

void HandleHotkeys(AppState& s) {
    bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    bool help = IsKeyPressed(KEY_H) || IsKeyPressed(KEY_F1);
    bool report = IsKeyPressed(KEY_L);
    bool neighbors = IsKeyPressed(KEY_N) && s.a;
    if (s.showHelp || s.showReport || s.showNeighbors) {
        if (IsKeyPressed(KEY_ESCAPE) || help || report || neighbors)
            s.showHelp = s.showReport = s.showNeighbors = false;
        return;
    }
    if (help || report || neighbors) {
        s.showHelp = help;
        s.showReport = report;
        s.showNeighbors = neighbors;
        return;
    }
    if (IsKeyPressed(KEY_SLASH) || (ctrlDown && IsKeyPressed(KEY_F))) {
        OpenSearch(s, 0);
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) AppClearSelection(s);
    for (int i = 0; i < 3; ++i)
        if (IsKeyPressed(KEY_F2 + i)) AppExample(s, i);
    if (IsKeyPressed(KEY_F6)) AppSyntheticExample(s);
    if (IsKeyPressed(KEY_Y)) AppSetMode(s, Mode::Yen);
    if (IsKeyPressed(KEY_E)) AppSetMode(s, Mode::Flow);
    if (IsKeyPressed(KEY_S)) AppSetMode(s, Mode::Strong);
    if (IsKeyPressed(KEY_K)) AppSetMode(s, Mode::Kruskal);
    if (IsKeyPressed(KEY_P)) AppSetMode(s, Mode::Prim);
    if (IsKeyPressed(KEY_J)) AppSetMode(s, Mode::Tarjan);
    if (IsKeyPressed(KEY_V)) AppSetMode(s, Mode::Route);
    if (IsKeyPressed(KEY_SPACE)) {
        if (s.mode == Mode::Yen) {
            if (s.alternatives.paths.size) s.rank = (s.rank + 1) % s.alternatives.paths.size;
        } else if (s.mode == Mode::Flow)
            s.showWidest = !s.showWidest;
        else {
            s.route = Route((int(s.route) + 1) % 3);
            AppSetMode(s, Mode::Route);
        }
    }
    if (IsKeyPressed(KEY_M)) s.models = !s.models;
    if (IsKeyPressed(KEY_W)) {
        bool& labels = s.mode == Mode::Flow ? s.showTraffic : s.weights;
        labels = !labels;
    }
    if (IsKeyPressed(KEY_B)) AppCutLink(s);

    if (IsKeyPressed(KEY_C)) {
        s.colorByComponent = !s.colorByComponent;
        AppSetStatus(s, "Component colours %s  (%d components)", s.colorByComponent ? "on" : "off",
                     s.comps.count);
    }

    if (IsKeyPressed(KEY_T)) {
        s.labelsAll = !s.labelsAll;
    }

    if (IsKeyPressed(KEY_G)) {
        s.showGlobe = !s.showGlobe;
    }

    if (IsKeyPressed(KEY_D)) {
        AppCycleDirection(s);
    }

    if (IsKeyPressed(KEY_HOME)) {
        AppResetView(s);
    }

    if (IsKeyPressed(KEY_F) && !ctrlDown && s.a != nullptr) {
        AppFocus(s, s.a);
    }

    if ((IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_X)) && s.a) {
        AppDeleteSelected(s);
    }

    if (IsKeyPressed(KEY_F5) || IsKeyPressed(KEY_R)) {
        if (!AppReload(s)) AppSetStatus(s, "Nothing to reload");
    }

    if (s.a != nullptr) {
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) {
            AppSetHops(s, s.k + 1);
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) {
            AppSetHops(s, s.k - 1);
        }

        for (int number = 1; number <= 9; ++number) {
            if (IsKeyPressed(KEY_ZERO + number)) {
                AppSetHops(s, number);
            }
        }
    }
}
