#include "scene.h"
#include "raymath.h"
#include "rlgl.h"
#include <initializer_list>

namespace scene {
void DrawDevice(Renderer& r, const AppState& s, const Node* n, float size) {
    Model& model = n->router ? r.router : r.server;
    if (!s.models || !model.meshCount || s.graph.nodes.size > 60) {
        DrawSphereEx(ToRaylib(n->scene), size * .77f, 8, 10, NodeColor(s, n));
        return;
    }
    // face the viewer while the camera moves around the map
    Matrix turn =
        MatrixMultiply(MatrixRotateY((n->router ? 0.f : PI * .5f) - .42f), MatrixRotateX(.32f - s.cam.pitch));
    model.transform = MatrixMultiply(turn, MatrixRotateY(s.cam.yaw));
    DrawModel(model, ToRaylib(n->scene), size, WHITE);
}

static void LoadDevice(Model& model, const char* file, Shader shader) {
    if (!FileExists(file)) return;
    model = LoadModel(file);
    if (shader.id) {
        for (int i = 0; i < model.materialCount; ++i) model.materials[i].shader = shader;
    }
}

static void ReleaseDevice(Model& model) {
    if (!model.materials && !model.meshes) return;
    // raylib leaves textures owned by the caller
    for (int i = 0; i < model.materialCount; ++i) {
        Material& m = model.materials[i];
        for (int slot :
             {MATERIAL_MAP_ALBEDO, MATERIAL_MAP_EMISSION, MATERIAL_MAP_NORMAL, MATERIAL_MAP_METALNESS}) {
            Texture2D t = m.maps[slot].texture;
            if (t.id && t.id != rlGetTextureIdDefault()) UnloadTexture(t);
        }
    }
    UnloadModel(model);
}

void LoadDevices(Renderer& r) {
    r.device = LoadShader("assets/shaders/device.vs", "assets/shaders/device.fs");
    LoadDevice(r.router, "assets/3dmodels/router.glb", r.device);
    LoadDevice(r.server, "assets/3dmodels/server.glb", r.device);
}

void UnloadDevices(Renderer& r) {
    ReleaseDevice(r.router);
    ReleaseDevice(r.server);
    if (r.device.id && r.device.id != rlGetShaderIdDefault()) UnloadShader(r.device);
}
}
