#include "scene.h"
#include "rlgl.h"

namespace scene {
void LoadGlobe(Renderer& r) {
    r.earth = LoadModelFromMesh(GenMeshSphere(98, 96, 144));
    r.globe = LoadShader("assets/shaders/globe.vs", "assets/shaders/globe.fs");
    r.map = LoadTexture("assets/textures/earth.png");
    if (r.map.id) {
        GenTextureMipmaps(&r.map);
        SetTextureFilter(r.map, TEXTURE_FILTER_TRILINEAR);
        r.earth.materials[0].shader = r.globe;
        SetMaterialTexture(&r.earth.materials[0], MATERIAL_MAP_ALBEDO, r.map);
    }
}

void UnloadGlobe(Renderer& r) {
    UnloadModel(r.earth);
    if (r.map.id) UnloadTexture(r.map);
    if (r.globe.id && r.globe.id != rlGetShaderIdDefault()) UnloadShader(r.globe);
}

void DrawGlobe(Renderer& r, const Camera3D& cam) {
    if (r.map.id) {
        SetShaderValue(r.globe, GetShaderLocation(r.globe, "eye"), &cam.position, SHADER_UNIFORM_VEC3);
        DrawModel(r.earth, {}, 1, WHITE);
    } else
        DrawSphereEx({}, 98, 48, 64, Color{25, 56, 78, 255});
}
}
