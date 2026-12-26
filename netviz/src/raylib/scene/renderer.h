#pragma once
#include "raylib.h"
#include "app/app_state.h"

struct Renderer {
    Model router{}, server{}, earth{};
    Texture2D map{};
    Shader globe{}, device{};
};

void RendererInit(Renderer& r);
void RendererShutdown(Renderer& r);
Camera3D MakeRaylibCamera(const OrbitCamera& c);
void RenderScene(Renderer& r, const AppState& s, const Camera3D& cam);
void RenderLabels(const AppState& s, const Camera3D& cam);
