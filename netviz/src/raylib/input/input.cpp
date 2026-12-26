#include "input.h"
#include "raylib/ui/ui.h"

static void HandleDroppedFile(AppState& s) {
    if (!IsFileDropped()) return;

    FilePathList files = LoadDroppedFiles();
    if (files.count > 0) {
        AppLoadFile(s, files.paths[0]);
    }
    UnloadDroppedFiles(files);
}

void AppHandleInput(AppState& s) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    s.now = GetTime();

    HandleDroppedFile(s);

    bool modal = s.showHelp || s.showNeighbors || s.showReport || s.search.active;
    if (s.search.active)
        HandleSearchKeys(s);
    else
        HandleHotkeys(s);

    Vector2 mouse = GetMousePosition();
    bool overUi = modal || UiPointOverPanel(s, mouse.x, mouse.y, screenWidth, screenHeight);
    bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    Vector2 mouseDelta = GetMouseDelta();

    HandleLeftMouse(s, mouse, mouseDelta, overUi, shiftDown, screenHeight);
    HandlePanAndZoom(s, mouseDelta, overUi, screenHeight);
    if (s.graph.geo && s.showGlobe && s.cam.distance < 113.f) s.cam.distance = 113.f;
}
