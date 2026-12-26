#include "scene.h"
#include "geometry/picking.h"
#include "raylib/ui/ui.h"

using namespace scene;

Color scene::NodeColor(const AppState& s, const Node* node) {
    if (s.mode == Mode::Strong) return GroupColor(s.groups.group[node->index]);
    if (s.mode == Mode::Flow && s.flow.sourceSide && !s.showWidest)
        return s.flow.sourceSide[node->index] ? blue : violet;
    if (node == s.a) return gold;
    if (node == s.b) return violet;
    if (s.mode == Mode::Route && !s.b && s.hopOf && s.hopOf[node->index] > 0)
        return ColorFromHSV(155.f + 9.f * s.hopOf[node->index], .7f, 1.f);
    if (s.colorByComponent) return ColorFromHSV(std::fmod(194 + node->component * 137.5f, 360.f), .65f, 1);
    return blue;
}

void RendererInit(Renderer& r) {
    LoadDevices(r);
    LoadGlobe(r);
}

void RendererShutdown(Renderer& r) {
    UnloadDevices(r);
    UnloadGlobe(r);
}

Camera3D MakeRaylibCamera(const OrbitCamera& c) {
    return {ToRaylib(OrbitPosition(c)), ToRaylib(c.target), {0, 1, 0}, c.fovyDeg, CAMERA_PERSPECTIVE};
}

void RenderScene(Renderer& r, const AppState& s, const Camera3D& cam) {
    if (Globe(s)) DrawGlobe(r, cam);
    DrawLinks(s);
    Vec3 eye = OrbitPosition(s.cam);
    Vec3 pixel = V3Scale(OrbitRight(s.cam), s.cam.distance / GetScreenHeight());
    int budget = kMaxHighlightNodes;
    for (int i = 0; i < s.graph.nodes.size; ++i) {
        const Node* node = s.graph.nodes.data[i];
        if (Globe(s) && !GlobeVisible(node->scene, eye)) continue;
        bool nearby = s.mode == Mode::Route && !s.b && s.hopOf && s.hopOf[i] >= 0 && budget > 0;
        if (nearby) --budget;
        if (s.largeMode && node != s.a && node != s.b && !nearby) {
            DrawLine3D(ToRaylib(V3Sub(node->scene, pixel)), ToRaylib(V3Add(node->scene, pixel)),
                       NodeColor(s, node));
        } else {
            DrawDevice(r, s, node, s.largeMode ? 1.25f : s.nodeRadius);
        }
    }
}
