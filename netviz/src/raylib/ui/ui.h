#pragma once
#include "app/app_state.h"
#include "raylib.h"

bool UiPointOverPanel(const AppState& s, float x, float y, int width, int height);
void UiDraw(AppState& s);
void UiTag(Vector2 center, const char* id, Color color, int size);
void UiShutdown();

Color GroupColor(int group);
