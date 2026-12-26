#pragma once
#include "app/app_state.h"
#include "raylib.h"

void AppHandleInput(AppState& s);

void HandleHotkeys(AppState& s);
void OpenSearch(AppState& s, int slot);
void HandleSearchKeys(AppState& s);
void HandleLeftMouse(AppState& s, Vector2 mouse, Vector2 mouseDelta, bool overUi, bool shiftDown,
                     int screenHeight);
void HandlePanAndZoom(AppState& s, Vector2 mouseDelta, bool overUi, int screenHeight);
