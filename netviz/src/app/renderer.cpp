// renderer.cpp - draws the 3D scene: nodes, connections, routes and labels.
#include "renderer.h"
#include <cmath>
#include "raymath.h"
#include "rlgl.h"

namespace {

// -----------------------------------------------------------------------------
// Colours (all scene colours are defined here)
// -----------------------------------------------------------------------------

// Normal nodes and arcs
const Color kNodeBase = {  60, 120, 200, 255 };   // blue
const Color kNodeDim  = { 205, 210, 218, 255 };   // light grey while something is selected
const Color kEdgeBase = {  25,  65, 145, 200 };   // dark blue
const Color kEdgeDim  = { 210, 214, 220,  90 };   // light grey while something is selected

// Selection and route colours (these match the panels in ui.cpp)
const Color kSourceCol = { 220,  30,  30, 255 };  // selected A: red
const Color kTargetCol = { 240,  70, 190, 255 };  // selected B: magenta
const Color kPathCol   = {  20, 180,  80, 255 };  // shortest path: green

// -----------------------------------------------------------------------------
// GLSL shaders
// -----------------------------------------------------------------------------
//
// The sphere shader adds a key light, a soft rim, and a small white highlight.
// The glow shader draws an oversized sphere with an additive, fading halo.
// These strings are kept unchanged so the rendered image stays identical.

const char* kVertSphere =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec3 vertexNormal;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "out vec3 fragPos;\n"
    "out vec3 fragNormal;\n"
    "void main() {\n"
    "    fragPos    = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    fragNormal = normalize(mat3(matModel) * vertexNormal);\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

const char* kFragSphere =
    "#version 330\n"
    "in vec3 fragPos;\n"
    "in vec3 fragNormal;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 viewPos;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec3 N   = normalize(fragNormal);\n"
    "    vec3 V   = normalize(viewPos - fragPos);\n"
    "    vec3 L   = normalize(V + vec3(-0.5, 0.75, 0.3));\n"
    "    float diff = max(dot(N, L), 0.0);\n"
    "    float rim  = pow(1.0 - max(dot(N, V), 0.0), 2.5);\n"
    "    float spec = pow(max(dot(N, normalize(L + V)), 0.0), 60.0) * 0.45;\n"
    "    vec3 col = colDiffuse.rgb * (0.22 + 0.78 * diff)\n"
    "             + colDiffuse.rgb * 0.18 * rim\n"
    "             + vec3(1.0) * spec;\n"
    "    finalColor = vec4(col, 1.0);\n"
    "}\n";

const char* kVertGlow =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec3 vertexNormal;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "out vec3 fragNormal;\n"
    "out vec3 fragPos;\n"
    "void main() {\n"
    "    fragNormal  = normalize(mat3(matModel) * vertexNormal);\n"
    "    fragPos     = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

const char* kFragGlow =
    "#version 330\n"
    "in vec3 fragNormal;\n"
    "in vec3 fragPos;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 viewPos;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "    vec3 V  = normalize(viewPos - fragPos);\n"
    "    float f = 1.0 - max(dot(fragNormal, V), 0.0);\n"
    "    f = pow(f, 1.6);\n"
    "    finalColor = vec4(colDiffuse.rgb, colDiffuse.a * f);\n"
    "}\n";

// -----------------------------------------------------------------------------
// Colour helpers
// -----------------------------------------------------------------------------

Vector3 ToRaylib(Vec3 v) {
    return Vector3{ v.x, v.y, v.z };
}

Color ScaleAlpha(Color color, float alphaFactor) {
    return Color{
        color.r,
        color.g,
        color.b,
        static_cast<unsigned char>(color.a * alphaFactor)
    };
}

Color BlendColors(Color first, Color second, float amount) {
    unsigned char r = static_cast<unsigned char>(first.r + (second.r - first.r) * amount);
    unsigned char g = static_cast<unsigned char>(first.g + (second.g - first.g) * amount);
    unsigned char b = static_cast<unsigned char>(first.b + (second.b - first.b) * amount);
    return Color{ r, g, b, 255 };
}

// Give each connected component its own hue.
Color ComponentColor(int component, float saturation, float value) {
    float hue = std::fmod(static_cast<float>(component) * 137.508f, 360.0f);
    return ColorFromHSV(hue, saturation, value);
}

// Start node is red. Other hop levels move from dark blue toward deep violet.
Color HopColor(int hop, int maxHop) {
    if (hop <= 0) return kSourceCol;

    float t = 0.0f;
    if (maxHop > 1) t = static_cast<float>(hop - 1) / static_cast<float>(maxHop - 1);

    return ColorFromHSV(220.0f + 55.0f * t, 0.88f, 0.62f);
}

// -----------------------------------------------------------------------------
// Drawing helpers
// -----------------------------------------------------------------------------

// Draw a filled sphere, using the lit shader when it is available.
void DrawNodeSphere(Renderer& r, Vec3 position, float radius, Color color) {
    if (!r.lit) {
        DrawSphereEx(ToRaylib(position), radius, 16, 16, color);
        return;
    }

    r.sphereMat.maps[MATERIAL_MAP_DIFFUSE].color = color;

    Matrix transform = MatrixMultiply(
        MatrixScale(radius, radius, radius),
        MatrixTranslate(position.x, position.y, position.z));
    DrawMesh(r.sphere, r.sphereMat, transform);
}

// Draw two transparent additive spheres around a node to create a soft halo.
void DrawGlowHalo(Renderer& r, Vec3 position, float nodeRadius, Color glowColor,
                  float scale1, float alpha1,
                  float scale2, float alpha2) {
    if (!r.glowLit) return;

    rlEnableColorBlend();
    rlSetBlendMode(RL_BLEND_ADDITIVE);

    // Inner glow layer.
    r.glowMat.maps[MATERIAL_MAP_DIFFUSE].color = ScaleAlpha(glowColor, alpha1);
    Matrix innerTransform = MatrixMultiply(
        MatrixScale(nodeRadius * scale1, nodeRadius * scale1, nodeRadius * scale1),
        MatrixTranslate(position.x, position.y, position.z));
    DrawMesh(r.sphere, r.glowMat, innerTransform);

    // Outer glow layer.
    r.glowMat.maps[MATERIAL_MAP_DIFFUSE].color = ScaleAlpha(glowColor, alpha2);
    Matrix outerTransform = MatrixMultiply(
        MatrixScale(nodeRadius * scale2, nodeRadius * scale2, nodeRadius * scale2),
        MatrixTranslate(position.x, position.y, position.z));
    DrawMesh(r.sphere, r.glowMat, outerTransform);

    rlSetBlendMode(RL_BLEND_ALPHA);
}

// Draw one arc as a line. A directed arc also gets a cone-shaped arrowhead.
// An undirected link is stored as two arcs, but it is drawn only once: by the
// endpoint with the smaller node index.
void DrawArcLine(const Node* from, const Edge& edge, Color color, float nodeRadius) {
    if (edge.undirectedLink && from->index > edge.to->index) return;

    Vec3 start = from->scene;
    Vec3 end = edge.to->scene;
    DrawLine3D(ToRaylib(start), ToRaylib(end), color);

    if (edge.undirectedLink) return;

    Vec3 difference = V3Sub(end, start);
    float length = V3Length(difference);
    float coneLength = nodeRadius * 2.2f;

    // Skip the arrowhead when the connection is too short to show it cleanly.
    if (length <= coneLength + nodeRadius * 2.0f) return;

    Vec3 direction = V3Scale(difference, 1.0f / length);
    Vec3 tip = V3Sub(end, V3Scale(direction, nodeRadius * 1.1f));
    Vec3 base = V3Sub(tip, V3Scale(direction, coneLength));

    DrawCylinderEx(ToRaylib(base), ToRaylib(tip),
                   nodeRadius * 0.6f, 0.0f, 7, color);
}

// Draw a thick tube for one leg of the shortest path.
void DrawThickSegment(Vec3 start, Vec3 end, float radius, Color color) {
    DrawCylinderEx(ToRaylib(start), ToRaylib(end), radius, radius, 8, color);
}

// -----------------------------------------------------------------------------
// Whole-graph drawing
// -----------------------------------------------------------------------------

Color BaseEdgeColor(const AppState& s, bool hasSelection, const Node* node) {
    if (hasSelection) return kEdgeDim;
    if (s.colorByComponent) return ComponentColor(node->component, 0.45f, 0.50f);
    return kEdgeBase;
}

Color BaseNodeColor(const AppState& s, bool hasSelection, const Node* node) {
    Color color = s.colorByComponent
        ? ComponentColor(node->component, 0.70f, 1.0f)
        : kNodeBase;

    if (!hasSelection) return color;

    if (s.colorByComponent) {
        return BlendColors(color, Color{ 210, 214, 220, 255 }, 0.78f);
    }
    return kNodeDim;
}

Color LargeNodeColor(const AppState& s, bool hasSelection, const Node* node) {
    Color color;
    if (s.colorByComponent) color = ComponentColor(node->component, 0.60f, 0.90f);
    else                    color = Color{ 80, 130, 200, 200 };

    if (!hasSelection) return color;

    if (s.colorByComponent) {
        Color blended = BlendColors(color, Color{ 215, 218, 224, 255 }, 0.78f);
        return ScaleAlpha(blended, 0.60f);
    }
    return Color{ 192, 198, 206, 145 };
}

// Normal mode: draw every connection and every node as full geometry.
void DrawFullGraph(Renderer& r, const AppState& s, bool hasSelection) {
    const Graph& graph = s.graph;
    float nodeRadius = s.nodeRadius;

    // Connections first, so spheres appear on top of the lines.
    for (int i = 0; i < graph.nodes.size; ++i) {
        const Node* node = graph.nodes.data[i];
        Color edgeColor = BaseEdgeColor(s, hasSelection, node);

        for (int j = 0; j < node->out.size; ++j) {
            DrawArcLine(node, node->out.data[j], edgeColor, nodeRadius);
        }
    }

    // Then all nodes that are not part of the highlighted k-hop set.
    for (int i = 0; i < graph.nodes.size; ++i) {
        const Node* node = graph.nodes.data[i];

        bool highlighted = hasSelection && s.hopOf != nullptr && s.hopOf[i] >= 0;
        if (highlighted) continue;

        Color nodeColor = BaseNodeColor(s, hasSelection, node);
        DrawNodeSphere(r, node->scene, nodeRadius, nodeColor);
    }
}

// Large mode: draw every node as a tiny horizontal dash. Full detail is
// reserved for the active k-hop neighbourhood and route.
void DrawLargeGraph(const AppState& s, bool hasSelection) {
    const Graph& graph = s.graph;

    // World-space size that is roughly 1 pixel at this camera distance.
    float pixelSize = s.cam.distance * 2.0f
        * std::tan(s.cam.fovyDeg * 0.5f * 3.14159265f / 180.0f)
        / static_cast<float>(GetScreenHeight());

    Vec3 halfDash = V3Scale(OrbitRight(s.cam), pixelSize * 1.4f);

    for (int i = 0; i < graph.nodes.size; ++i) {
        const Node* node = graph.nodes.data[i];
        Color color = LargeNodeColor(s, hasSelection, node);

        Vec3 left = V3Sub(node->scene, halfDash);
        Vec3 right = V3Add(node->scene, halfDash);
        DrawLine3D(ToRaylib(left), ToRaylib(right), color);
    }
}

// -----------------------------------------------------------------------------
// Highlighted neighbourhood, route and selected endpoints
// -----------------------------------------------------------------------------

void DrawKHopNeighborhood(Renderer& r, const AppState& s, float highlightedRadius) {
    if (s.a == nullptr || s.hopOf == nullptr) return;

    const Graph& graph = s.graph;
    float nodeRadius = s.nodeRadius;

    int shownCount = s.khop.count;
    if (shownCount > kMaxHighlightNodes) shownCount = kMaxHighlightNodes;

    int edgeBudget = kMaxHighlightEdges;

    // Highlighted connections first.
    for (int i = 0; i < shownCount; ++i) {
        const Node* node = graph.nodes.data[s.khop.nodes[i]];

        for (int j = 0; j < node->out.size && edgeBudget > 0; ++j) {
            const Edge& edge = node->out.data[j];
            int nextHop = s.hopOf[edge.to->index];

            if (nextHop < 0) continue;                    // neighbour is outside the set

            int currentHop = s.hopOf[node->index];
            int hopDifference = nextHop - currentHop;

            // Only connect nodes that are on the same level or adjacent levels.
            if (hopDifference > 1 || hopDifference < -1) continue;

            int fartherHop = currentHop > nextHop ? currentHop : nextHop;
            int colorHop = (fartherHop == 0) ? 1 : fartherHop;

            Color edgeColor = HopColor(colorHop, s.khop.maxHop);
            edgeColor = ScaleAlpha(edgeColor, 0.85f);

            DrawArcLine(node, edge, edgeColor, nodeRadius);
            edgeBudget--;
        }
    }

    // Then the highlighted spheres. Only the hop-1 ring gets a glow halo.
    for (int i = 0; i < shownCount; ++i) {
        const Node* node = graph.nodes.data[s.khop.nodes[i]];
        int hop = s.khop.hops[i];

        Color nodeColor = HopColor(hop, s.khop.maxHop);
        DrawNodeSphere(r, node->scene, highlightedRadius, nodeColor);

        if (hop == 1) {
            DrawGlowHalo(r, node->scene, highlightedRadius, nodeColor,
                         1.9f, 0.28f, 2.8f, 0.12f);
        }
    }
}

void DrawShortestPath(Renderer& r, const AppState& s, float highlightedRadius) {
    if (!s.path.found || s.path.length <= 1) return;

    const Graph& graph = s.graph;

    // Thick green tubes for the path legs.
    for (int i = 0; i + 1 < s.path.length; ++i) {
        const Node* first = graph.nodes.data[s.path.nodes[i]];
        const Node* second = graph.nodes.data[s.path.nodes[i + 1]];

        DrawThickSegment(first->scene, second->scene,
                         highlightedRadius * 0.32f, kPathCol);
    }

    // Green spheres and glow for the inner path nodes.
    for (int i = 1; i + 1 < s.path.length; ++i) {
        Vec3 position = graph.nodes.data[s.path.nodes[i]]->scene;
        float pathRadius = highlightedRadius * 1.05f;

        DrawNodeSphere(r, position, pathRadius, kPathCol);
        DrawGlowHalo(r, position, pathRadius, kPathCol,
                     1.85f, 0.30f, 2.70f, 0.13f);
    }
}

void DrawSelectedEndpoint(Renderer& r, const Node* node, float highlightedRadius, Color color) {
    float radius = highlightedRadius * 1.55f;

    DrawNodeSphere(r, node->scene, radius, color);

    // Two layers near the sphere plus one wide, faint bloom.
    DrawGlowHalo(r, node->scene, radius, color, 1.65f, 0.50f, 2.40f, 0.25f);
    DrawGlowHalo(r, node->scene, radius, color, 3.20f, 0.09f, 0.00f, 0.00f);
}

// -----------------------------------------------------------------------------
// Labels (drawn in 2D screen space after the 3D scene)
// -----------------------------------------------------------------------------

void DrawLabel(const Camera3D& camera, const Node* node, Color textColor, int fontSize,
               Vec3 cameraPosition, Vec3 cameraForward, bool showGlobe) {
    Vec3 toNode = V3Sub(node->scene, cameraPosition);

    if (V3Dot(toNode, cameraForward) <= 0.0f) return;              // behind camera
    if (showGlobe && V3Dot(node->scene, cameraPosition) < 0.0f) return;  // far side of globe

    Vector2 screenPosition = GetWorldToScreen(ToRaylib(node->scene), camera);
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    // Skip labels well outside the window.
    if (screenPosition.x < -50 || screenPosition.x > screenWidth + 50 ||
        screenPosition.y < -50 || screenPosition.y > screenHeight + 50) {
        return;
    }

    int textWidth = MeasureText(node->id.c_str(), fontSize);
    int textX = static_cast<int>(screenPosition.x) - textWidth / 2;
    int textY = static_cast<int>(screenPosition.y) - fontSize - 12;

    // Light rounded pill behind the ID so it stays readable over the scene.
    Rectangle background = {
        static_cast<float>(textX - 5),
        static_cast<float>(textY - 2),
        static_cast<float>(textWidth + 10),
        static_cast<float>(fontSize + 6)
    };
    DrawRectangleRounded(background, 0.4f, 4, Color{ 230, 235, 245, 210 });

    DrawText(node->id.c_str(), textX, textY, fontSize, textColor);
}

}  // namespace

// =============================================================================
// Public API
// =============================================================================

void RendererInit(Renderer& r) {
    // One high-resolution sphere mesh is reused for every node.
    r.sphere = GenMeshSphere(1.0f, 20, 20);

    // Lit sphere shader and material.
    r.sphereShader = LoadShaderFromMemory(kVertSphere, kFragSphere);
    r.lit = (r.sphereShader.id != 0 && r.sphereShader.id != rlGetShaderIdDefault());
    r.sphereMat = LoadMaterialDefault();

    if (r.lit) {
        r.sphereShader.locs[SHADER_LOC_MATRIX_MODEL] =
            GetShaderLocation(r.sphereShader, "matModel");
        r.sphereViewPosLoc = GetShaderLocation(r.sphereShader, "viewPos");
        r.sphereMat.shader = r.sphereShader;
    }

    // Glow shader and material.
    r.glowShader = LoadShaderFromMemory(kVertGlow, kFragGlow);
    r.glowLit = (r.glowShader.id != 0 && r.glowShader.id != rlGetShaderIdDefault());
    r.glowMat = LoadMaterialDefault();

    if (r.glowLit) {
        r.glowShader.locs[SHADER_LOC_MATRIX_MODEL] =
            GetShaderLocation(r.glowShader, "matModel");
        r.glowViewPosLoc = GetShaderLocation(r.glowShader, "viewPos");
        r.glowMat.shader = r.glowShader;
    }
}

void RendererShutdown(Renderer& r) {
    if (r.lit) UnloadShader(r.sphereShader);
    if (r.glowLit) UnloadShader(r.glowShader);

    // The default shader belongs to raylib, so only forget the pointer.
    r.sphereMat.shader = Shader{ 0, nullptr };
    r.glowMat.shader = Shader{ 0, nullptr };

    MemFree(r.sphereMat.maps);
    MemFree(r.glowMat.maps);
    r.sphereMat.maps = nullptr;
    r.glowMat.maps = nullptr;

    UnloadMesh(r.sphere);
}

Camera3D MakeRaylibCamera(const OrbitCamera& orbit) {
    Vec3 position = OrbitPosition(orbit);

    Camera3D camera = {};
    camera.position = { position.x, position.y, position.z };
    camera.target = { orbit.target.x, orbit.target.y, orbit.target.z };
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = orbit.fovyDeg;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

// Called between BeginMode3D and EndMode3D.
void RenderScene(Renderer& r, const AppState& s, const Camera3D& cam) {
    const Graph& graph = s.graph;
    if (graph.nodes.size == 0) return;

    bool hasSelection = (s.a != nullptr);
    float nodeRadius = s.nodeRadius;

    // Highlighted nodes are never smaller than 0.9, even in huge graphs.
    float highlightedRadius = (nodeRadius > 0.9f) ? nodeRadius : 0.9f;

    // Both shaders need the camera position for lighting.
    float viewPosition[3] = { cam.position.x, cam.position.y, cam.position.z };
    if (r.lit) {
        SetShaderValue(r.sphereShader, r.sphereViewPosLoc, viewPosition, SHADER_UNIFORM_VEC3);
    }
    if (r.glowLit) {
        SetShaderValue(r.glowShader, r.glowViewPosLoc, viewPosition, SHADER_UNIFORM_VEC3);
    }

    // Subtle wireframe globe for geographic datasets.
    if (graph.geo && s.showGlobe) {
        DrawSphereWires({ 0, 0, 0 }, 98.0f, 9, 18, Color{ 180, 200, 230, 180 });
    }

    // 1. Whole graph: full geometry for small graphs, dashes for large ones.
    if (!s.largeMode) DrawFullGraph(r, s, hasSelection);
    else              DrawLargeGraph(s, hasSelection);

    // 2. k-hop neighbourhood around A.
    DrawKHopNeighborhood(r, s, highlightedRadius);

    // 3. Shortest route from A to B.
    DrawShortestPath(r, s, highlightedRadius);

    // 4. Selected endpoints, drawn last so they appear on top.
    if (s.a != nullptr) {
        DrawSelectedEndpoint(r, s.a, highlightedRadius, kSourceCol);
    }
    if (s.b != nullptr) {
        DrawSelectedEndpoint(r, s.b, highlightedRadius, kTargetCol);
    }
}

// Called after EndMode3D, so labels are drawn in 2D screen space.
void RenderLabels(const AppState& s, const Camera3D& cam) {
    const Graph& graph = s.graph;
    if (graph.nodes.size == 0) return;

    Vec3 cameraPosition = V3(cam.position.x, cam.position.y, cam.position.z);
    Vec3 cameraForward = OrbitForward(s.cam);
    bool showGlobe = graph.geo && s.showGlobe;

    // In small graphs, label every node.
    if (s.labelsAll && graph.nodes.size <= 350) {
        Color dimColor;
        if (s.a != nullptr) dimColor = Color{ 60, 80, 130, 220 };
        else                dimColor = Color{ 40, 60, 110, 230 };

        for (int i = 0; i < graph.nodes.size; ++i) {
            DrawLabel(cam, graph.nodes.data[i], dimColor, 15,
                      cameraPosition, cameraForward, showGlobe);
        }
    }

    // Labels for hop-1 neighbours of A, at most 50.
    if (s.a != nullptr && s.hopOf != nullptr) {
        int drawn = 0;

        for (int i = 0; i < s.khop.count && drawn < 50; ++i) {
            if (s.khop.hops[i] > 1) break;

            const Node* node = graph.nodes.data[s.khop.nodes[i]];
            DrawLabel(cam, node, Color{ 15, 60, 155, 255 }, 15,
                      cameraPosition, cameraForward, showGlobe);
            drawn++;
        }
    }

    // Labels for every node on the shortest path.
    if (s.path.found) {
        for (int i = 0; i < s.path.length; ++i) {
            const Node* node = graph.nodes.data[s.path.nodes[i]];
            DrawLabel(cam, node, kPathCol, 16,
                      cameraPosition, cameraForward, showGlobe);
        }
    }

    // Selected endpoints always get the largest labels.
    if (s.a != nullptr) {
        DrawLabel(cam, s.a, kSourceCol, 18, cameraPosition, cameraForward, showGlobe);
    }
    if (s.b != nullptr) {
        DrawLabel(cam, s.b, kTargetCol, 18, cameraPosition, cameraForward, showGlobe);
    }
}
