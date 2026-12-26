#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "raylib.h"
#include "app/app_state.h"
#include "raylib/input/input.h"
#include "raylib/scene/renderer.h"
#include "raylib/ui/ui.h"

static bool AutoShotDue(int frame);

int main(int argc, char** argv) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);

    InitWindow(1320, 800, "NetViz | Network Lab");
    if (!IsWindowReady()) {
        std::fprintf(stderr, "No display available. Run make demo for the terminal reports.\n");
        return 1;
    }
    SetWindowMinSize(1040, 660);
    SetExitKey(KEY_NULL);
    if (argc == 1 && !FileExists("data/backbone.txt")) ChangeDirectory(GetApplicationDirectory());
    SetTargetFPS(60);

    SetTextureFilter(GetFontDefault().texture, TEXTURE_FILTER_BILINEAR);

    AppState state;
    AppInit(state);
    Renderer renderer;
    RendererInit(renderer);
    state.now = GetTime();

    if (argc >= 3 && std::strcmp(argv[1], "--synthetic") == 0) {
        int n = std::atoi(argv[2]);
        unsigned long long seed = argc >= 4 ? std::strtoull(argv[3], nullptr, 10) : 42ULL;
        if (n < 1) n = 1000;
        AppLoadSynthetic(state, n, seed);
    } else if (argc >= 2) {
        AppLoadFile(state, argv[1]);
    } else {
        AppExample(state, 0);
    }

    if (const char* e = std::getenv("NETVIZ_K")) AppSetHops(state, std::atoi(e));
    if (const char* e = std::getenv("NETVIZ_A")) AppSelectSource(state, GraphFindNode(state.graph, e));
    if (const char* e = std::getenv("NETVIZ_B")) AppSelectTarget(state, GraphFindNode(state.graph, e));
    if (std::getenv("NETVIZ_COLORS")) state.colorByComponent = true;

    if (const char* mode = std::getenv("NETVIZ_MODE")) {
        if (!std::strcmp(mode, "yen")) AppSetMode(state, Mode::Yen);
        if (!std::strcmp(mode, "flow")) AppSetMode(state, Mode::Flow);
        if (!std::strcmp(mode, "strong")) AppSetMode(state, Mode::Strong);
        if (!std::strcmp(mode, "prim")) AppSetMode(state, Mode::Prim);
        if (!std::strcmp(mode, "kruskal")) AppSetMode(state, Mode::Kruskal);
        if (!std::strcmp(mode, "tarjan")) AppSetMode(state, Mode::Tarjan);
    }
    int frame = 0;
    while (!WindowShouldClose()) {
        AppHandleInput(state);
        if (AutoShotDue(frame++)) {
            TakeScreenshot("netviz_autoshot.png");
            break;
        }

        Camera3D cam = MakeRaylibCamera(state.cam);

        BeginDrawing();
        ClearBackground(Color{7, 15, 28, 255});

        BeginMode3D(cam);
        RenderScene(renderer, state, cam);
        EndMode3D();

        RenderLabels(state, cam);
        UiDraw(state);
        EndDrawing();
    }

    UiShutdown();
    RendererShutdown(renderer);
    AppShutdown(state);
    CloseWindow();
    return 0;
}

static bool AutoShotDue(int frame) {
    const char* env = std::getenv("NETVIZ_AUTOSHOT");
    return env && frame == std::atoi(env);
}
