#pragma once
#include "renderer.h"
#include <cmath>

namespace scene {
constexpr Color mint{61, 255, 192, 255};
constexpr Color gold{255, 192, 83, 255};
constexpr Color blue{109, 198, 255, 255};
constexpr Color violet{211, 160, 255, 255};
constexpr Color red{255, 47, 68, 255};

inline Vector3 ToRaylib(Vec3 v) {
    return {v.x, v.y, v.z};
}

inline float Pulse(const AppState& s) {
    return 0.5f + 0.5f * std::sin(float(s.now * 4.5));
}

inline bool Globe(const AppState& s) {
    return s.graph.geo && s.showGlobe;
}

Color NodeColor(const AppState& s, const Node* node);
void DrawLinks(const AppState& s);
void DrawDevice(Renderer& r, const AppState& s, const Node* node, float size);
void LoadDevices(Renderer& r);
void UnloadDevices(Renderer& r);
void LoadGlobe(Renderer& r);
void DrawGlobe(Renderer& r, const Camera3D& cam);
void UnloadGlobe(Renderer& r);
}
