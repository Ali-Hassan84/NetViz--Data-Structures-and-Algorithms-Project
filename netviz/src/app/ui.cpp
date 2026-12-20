// ui.cpp - NetViz 3D — 2D HUD, panels, search box, help and load-report overlays.
//
// Revision 4 — "light" HUD:
//   • White background, light frosted-glass panels.
//   • Typography: Calibri for labels / headings (falls back to Space Grotesk),
//     JetBrains Mono for every metric / node ID (monospace => tabular numerals).
//   • Red accent for the selected node A (instead of amber).
//   • Extra info: neighbour names list, result timing, full current-node details.
#include "ui.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include "raylib.h"

namespace {

// -------------------------------------------------------------------------------------
// Palette — light theme
// -------------------------------------------------------------------------------------
const Color kSurface   = { 248, 250, 252, 220 };  // near-white frosted glass
const Color kSurfaceHi = { 240, 243, 248, 245 };  // denser surface for overlays / tooltips
const Color kHairline  = {  80, 100, 140,  40 };  // subtle blue-grey border
const Color kDivider   = { 100, 120, 160,  30 };  // faint dividers
const Color kSpecular  = { 255, 255, 255,  80 };  // top-edge highlight
const Color kReticle   = {  80, 110, 160,  90 };  // corner ticks — blue-grey
const Color kSlate     = {  70,  85, 110, 255 };  // dark-slate labels
const Color kSlateDim  = { 120, 140, 170, 255 };  // lighter units / axis
const Color kValue     = {  15,  20,  35, 255 };  // near-black values
const Color kCyan      = {   0, 130, 200, 255 };  // blue for hash metrics
const Color kAmber     = { 210,  50,  50, 255 };  // RED — selection A + route
const Color kTargetB   = { 200,  50, 170, 255 };  // matches renderer colour for node B
const Color kAlert     = { 190,  40,  40, 255 };  // rose-red for real errors only

float LimitToRange(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

Color Alpha(Color c, float a) {
    c.a = static_cast<unsigned char>(c.a * LimitToRange(a, 0.0f, 1.0f));
    return c;
}

// -------------------------------------------------------------------------------------
// Metrics
// -------------------------------------------------------------------------------------
const float kPanelW   = 340.0f;
const int   kPad      = 16;     // panel inner padding
const int   kHeaderH  = 38;     // panel title strip
const int   kRowH     = 22;     // key / value row
const float kRadiusPx = 6.0f;   // corner radius in pixels

// Panels may grow with their content, up to this height.
float MaxPanelHeight(int screenHeight) {
    float height = static_cast<float>(screenHeight) - 72.0f;
    return LimitToRange(height, 200.0f, 760.0f);
}

// -------------------------------------------------------------------------------------
// Fonts — lazily loaded, one atlas per (face, pixel size) so glyphs are rasterised at
// exactly the size they are drawn at (crisp, no bilinear smearing).
// Primary sans-serif: Calibri (Windows system font).  Falls back to Space Grotesk
// (bundled in assets/fonts/) then raylib default if neither is available.
// -------------------------------------------------------------------------------------
enum Face { SANS = 0, SANS_MED, MONO, MONO_MED, FACE_COUNT };
// Calibri regular / bold for sans; JetBrains Mono for mono (bundled)
const char* kFaceFile[FACE_COUNT] = {
    "calibri.ttf", "calibrib.ttf",
    "JetBrainsMono-Regular.ttf", "JetBrainsMono-Medium.ttf",
};
// Fallback font names tried in order if the primary isn't found
const char* kFaceFallback[FACE_COUNT] = {
    "SpaceGrotesk-Regular.ttf", "SpaceGrotesk-Medium.ttf",
    nullptr, nullptr,
};

struct FontSlot { int face; int size; bool custom; Font font; };
const int kMaxSlots = 24;
FontSlot g_fonts[kMaxSlots];
int      g_fontCount = 0;
bool     g_faceMissing[FACE_COUNT] = { false, false, false, false };

const char* FindFontFile(const char* name) {
    static char path[512];
    // Search order: bundled assets, Windows system fonts, app-relative path
    const char* dirs[] = {
        "assets/fonts/", "../assets/fonts/",
        "C:/Windows/Fonts/", nullptr
    };
    for (int i = 0; dirs[i]; ++i) {
        std::snprintf(path, sizeof(path), "%s%s", dirs[i], name);
        if (FileExists(path)) return path;
    }
    std::snprintf(path, sizeof(path), "%sassets/fonts/%s", GetApplicationDirectory(), name);
    if (FileExists(path)) return path;
    return nullptr;
}

Font GetFace(int face, int size) {
    for (int i = 0; i < g_fontCount; ++i)
        if (g_fonts[i].face == face && g_fonts[i].size == size) return g_fonts[i].font;
    if (g_fontCount >= kMaxSlots || g_faceMissing[face]) return GetFontDefault();

    // ASCII + the handful of typographic symbols the HUD uses.
    int cps[128];
    int n = 0;
    for (int c = 32; c < 127; ++c) cps[n++] = c;
    const int extra[] = { 0x00B5 /*µ*/, 0x00D7 /*×*/, 0x00B7 /*·*/, 0x2013 /*–*/,
                          0x2014 /*—*/, 0x2026 /*…*/, 0x2190, 0x2191, 0x2192, 0x2193,
                          0x2194 /*← ↑ → ↓ ↔*/, 0x21E7 /*⇧*/, 0x203A /*›*/, 0x25B8 /*▸*/ };
    for (int i = 0; i < int(sizeof(extra) / sizeof(extra[0])); ++i) {
        cps[n++] = extra[i];
    }

    FontSlot& slot = g_fonts[g_fontCount++];
    slot.face = face;
    slot.size = size;
    slot.custom = false;
    slot.font = GetFontDefault();

    // Try primary font file, then optional fallback
    const char* file = FindFontFile(kFaceFile[face]);
    if (!file && kFaceFallback[face]) file = FindFontFile(kFaceFallback[face]);
    if (!file) {
        g_faceMissing[face] = true;
        return slot.font;
    }
    Font f = LoadFontEx(file, size, cps, n);
    if (f.texture.id != 0) {
        SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
        slot.font = f;
        slot.custom = true;
    }
    return slot.font;
}

// Letter-spacing (tracking) per face — tight for mono, slightly open for caps headings.
float Tracking(int face, int size) {
    if (face == MONO || face == MONO_MED) return 0.0f;
    return size <= 11 ? 1.2f : 0.2f;
}

// Default font needs size >= 10 and spacing ~ size/10 to stay legible.
float SpacingFor(Font f, int face, int size) {
    if (f.texture.id == GetFontDefault().texture.id) return size / 10.0f;
    return Tracking(face, size);
}

void Text(int face, int size, float x, float y, Color c, const char* s) {
    Font f = GetFace(face, size);
    DrawTextEx(f, s, { std::floor(x), std::floor(y) }, static_cast<float>(size),
               SpacingFor(f, face, size), c);
}

float TextW(int face, int size, const char* s) {
    Font f = GetFace(face, size);
    return MeasureTextEx(f, s, static_cast<float>(size), SpacingFor(f, face, size)).x;
}

void TextF(int face, int size, float x, float y, Color c, const char* fmt, ...) {
    char buf[280];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Text(face, size, x, y, c, buf);
}

void TextRight(int face, int size, float right, float y, Color c, const char* s) {
    Text(face, size, right - TextW(face, size, s), y, c, s);
}

// -------------------------------------------------------------------------------------
// Surface primitives
// -------------------------------------------------------------------------------------
float Roundness(float w, float h, float radiusPx) {
    float m = w < h ? w : h;
    if (m <= 0) return 0;
    float r = 2.0f * radiusPx / m;
    return r > 1.0f ? 1.0f : r;
}

void RoundRect(Rectangle r, float radiusPx, Color c) {
    DrawRectangleRounded(r, Roundness(r.width, r.height, radiusPx), 8, c);
}

void RoundRectLine(Rectangle r, float radiusPx, Color c) {
    DrawRectangleRoundedLinesEx(r, Roundness(r.width, r.height, radiusPx), 8, 1.0f, c);
}

void HLine(float x0, float x1, float y, Color c) {
    DrawRectangle(static_cast<int>(x0), static_cast<int>(y),
                  static_cast<int>(x1 - x0), 1, c);
}

void VLine(float x, float y0, float y1, Color c) {
    DrawRectangle(static_cast<int>(x), static_cast<int>(y0),
                  1, static_cast<int>(y1 - y0), c);
}

// Frosted-glass surface: light fill, subtle border, top-edge highlight.
void Glass(Rectangle r, float radiusPx, Color fill) {
    // Thin drop-shadow for depth on the white canvas
    RoundRect({ r.x + 2, r.y + 3, r.width, r.height }, radiusPx, Color{ 0, 0, 0, 18 });
    RoundRect(r, radiusPx, fill);
    RoundRectLine(r, radiusPx, kHairline);
    HLine(r.x + radiusPx, r.x + r.width - radiusPx, r.y + 1, kSpecular);
}

// Small L-shaped reticle ticks just outside each corner (telemetry framing).
void Reticles(Rectangle panel) {
    const float offset = 4.0f;
    const float length = 7.0f;

    const float left = panel.x - offset;
    const float top = panel.y - offset;
    const float right = panel.x + panel.width + offset - 1;
    const float bottom = panel.y + panel.height + offset - 1;

    // Top-left corner
    HLine(left, left + length, top, kReticle);
    VLine(left, top, top + length, kReticle);

    // Top-right corner
    HLine(right - length + 1, right + 1, top, kReticle);
    VLine(right, top, top + length, kReticle);

    // Bottom-left corner
    HLine(left, left + length, bottom, kReticle);
    VLine(left, bottom - length + 1, bottom + 1, kReticle);

    // Bottom-right corner
    HLine(right - length + 1, right + 1, bottom, kReticle);
    VLine(right, bottom - length + 1, bottom + 1, kReticle);
}

// A realistic keycap: dark skirt, lighter face, inner top highlight, hairline edge.
// Returns the cap width.
float Keycap(float x, float y, const char* label, int size = 11) {
    const float padX = 6.0f, h = static_cast<float>(size) + 9.0f;
    float tw = TextW(MONO_MED, size, label);
    float w = tw + padX * 2 < h ? h : tw + padX * 2;
    RoundRect({ x, y + 1, w, h }, 4, Color{ 180, 190, 210, 255 });     // skirt / shadow
    RoundRect({ x, y, w, h - 1.5f }, 4, Color{ 220, 228, 240, 255 }); // key face
    RoundRectLine({ x, y, w, h }, 4, Color{ 100, 130, 180,  60 });
    HLine(x + 3, x + w - 3, y + 1, Color{ 255, 255, 255, 120 });       // top bevel
    Text(MONO_MED, size, x + (w - tw) * 0.5f, y + 4, Color{  30,  40,  70, 255 }, label);
    return w;
}

// Draws a chord like "Shift+Click" or alternatives like "/,Ctrl+F" as keycaps.
// Commas separate alternatives ("/" or "Ctrl+F"); plus signs separate keys
// that should be pressed together.
float KeyCombo(float x, float y, const char* spec, int size = 11) {
    std::string alternatives = spec;
    float currentX = x;

    size_t alternativeStart = 0;
    bool firstAlternative = true;

    while (alternativeStart <= alternatives.size()) {
        size_t alternativeEnd = alternatives.find(',', alternativeStart);
        if (alternativeEnd == std::string::npos) alternativeEnd = alternatives.size();

        std::string alternative = alternatives.substr(
            alternativeStart, alternativeEnd - alternativeStart);

        if (!firstAlternative) {
            Text(MONO, size, currentX + 3, y + 4, kSlateDim, "/");
            currentX += TextW(MONO, size, "/") + 6;
        }
        firstAlternative = false;

        size_t keyStart = 0;
        bool firstKey = true;

        while (keyStart <= alternative.size()) {
            size_t keyEnd = alternative.find('+', keyStart);
            if (keyEnd == std::string::npos) keyEnd = alternative.size();

            std::string key = alternative.substr(keyStart, keyEnd - keyStart);

            if (!firstKey) {
                Text(MONO, size, currentX + 2, y + 4, kSlateDim, "+");
                currentX += TextW(MONO, size, "+") + 4;
            }
            firstKey = false;

            currentX += Keycap(currentX, y, key.c_str(), size) + 2;

            if (keyEnd == alternative.size()) break;
            keyStart = keyEnd + 1;
        }

        if (alternativeEnd == alternatives.size()) break;
        alternativeStart = alternativeEnd + 1;
    }

    return currentX - x;
}

// Ease a value toward a target with frame-rate independent smoothing.
float Approach(float cur, float target, float speed) {
    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f;
    float k = 1.0f - std::exp(-speed * dt);
    return cur + (target - cur) * k;
}

bool MouseIn(Rectangle r) { return CheckCollisionPointRec(GetMousePosition(), r); }

// -------------------------------------------------------------------------------------
// Formatting
// -------------------------------------------------------------------------------------
const char* Duration(double ns) {
    static char ring[6][32];
    static int idx = 0;
    char* b = ring[idx++ % 6];
    if (ns < 1000.0)     std::snprintf(b, 32, "%.0f ns", ns);
    else if (ns < 1.0e6) std::snprintf(b, 32, "%.1f µs", ns / 1e3);
    else                 std::snprintf(b, 32, "%.2f ms", ns / 1e6);
    return b;
}

// Thousands separators: 1204567 -> "1,204,567".
const char* Group(long long v) {
    static char ring[6][32];
    static int idx = 0;
    char* out = ring[idx++ % 6];
    char raw[32];
    std::snprintf(raw, sizeof(raw), "%lld", v < 0 ? -v : v);
    int len = static_cast<int>(std::strlen(raw));
    int o = 0;
    if (v < 0) out[o++] = '-';
    for (int i = 0; i < len; ++i) {
        out[o++] = raw[i];
        int rem = len - 1 - i;
        if (rem > 0 && rem % 3 == 0) out[o++] = ',';
    }
    out[o] = '\0';
    return out;
}

// -------------------------------------------------------------------------------------
// Panel layout cursor
// -------------------------------------------------------------------------------------
struct Cursor {
    float x, right;   // inner content bounds
    float y;
};

// Panel chrome: glass surface, reticles, title strip with optional right meta text.
void PanelChrome(UiRect r, const char* title) {
    Rectangle rect{ r.x, r.y, r.w, r.h };
    Glass(rect, kRadiusPx, kSurface);
    Reticles(rect);
    // Title marker: tiny filled square, then the tracked uppercase title.
    DrawRectangle(static_cast<int>(r.x) + kPad, static_cast<int>(r.y) + 17, 4, 4, kSlate);
    Text(SANS_MED, 12, r.x + kPad + 12, r.y + 13, kValue, title);
    HLine(r.x + 1, r.x + r.w - 1, r.y + kHeaderH, kDivider);
}

// Section label: small tracked caps + optional right-aligned mono annotation.
void Section(Cursor& c, const char* label, const char* note = nullptr, bool divider = true) {
    if (divider) {
        c.y += 6;
        HLine(c.x - kPad + 1, c.right + kPad - 1, c.y, kDivider);
        c.y += 12;
    } else {
        c.y += 12;
    }
    Text(SANS_MED, 11, c.x, c.y, kSlateDim, label);
    if (note) TextRight(MONO, 11, c.right, c.y, kSlateDim, note);
    c.y += 22;
}

// Key / value row: slate label left, mono value right-aligned, optional dim unit suffix.
void Row(Cursor& c, const char* label, Color vc, const char* unit, const char* fmt, ...) {
    char buf[200];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Text(SANS, 13, c.x, c.y + 1, kSlate, label);
    float right = c.right;
    if (unit && *unit) {
        float uw = TextW(MONO, 12, unit);
        Text(MONO, 12, right - uw, c.y + 2, kSlateDim, unit);
        right -= uw + 6;
    }
    TextRight(MONO, 13, right, c.y + 1, vc, buf);
    c.y += kRowH;
}

// -------------------------------------------------------------------------------------
// Animated state (plain statics — UI-only, never read by the engine)
// -------------------------------------------------------------------------------------
float g_panelH[2]     = { 0, 0 };   // animated panel heights (left, right)
float g_contentH[2]   = { 0, 0 };   // last measured content heights
float g_linkHover[8]  = { 0 };

// -------------------------------------------------------------------------------------
// Dataset panel (left — minimized to essential graph info)
// -------------------------------------------------------------------------------------
void DrawDatasetPanel(const AppState& s, UiRect r) {
    PanelChrome(r, "DATASET");

    BeginScissorMode(static_cast<int>(r.x), static_cast<int>(r.y) + kHeaderH + 1,
                     static_cast<int>(r.w), static_cast<int>(r.h) - kHeaderH - 1);

    Cursor c{ r.x + kPad, r.x + r.w - kPad, r.y + kHeaderH };
    const Graph& g = s.graph;

    c.y += 10;
    char lbl[40];
    std::snprintf(lbl, sizeof(lbl), "%.26s",
                  s.sourceLabel.empty() ? "(none)" : s.sourceLabel.c_str());
    Row(c, "Source",    kValue, nullptr, "%s", lbl);
    Row(c, "Nodes",     kValue, nullptr, "%s", Group(g.nodes.size));
    Row(c, "Edges",     kValue, nullptr, "%s", Group(g.arcCount));
    Row(c, "Load time", kCyan,  "ms",    "%.1f", s.report.loadMs);

    EndScissorMode();
    g_contentH[0] = c.y + 8 - r.y;
}

// -------------------------------------------------------------------------------------
// Selection / route panel (right — minimized to node details, neighbours, timing)
// -------------------------------------------------------------------------------------
// FPS readout in the header strip of the right panel.
void DrawFpsCounter(UiRect r) {
    char fps[16];
    std::snprintf(fps, sizeof(fps), "%d", GetFPS());

    float unitWidth = TextW(MONO, 11, " FPS");
    float right = r.x + r.w - kPad;

    TextRight(MONO, 11, right, r.y + 14, kSlateDim, " FPS");
    TextRight(MONO, 11, right - unitWidth, r.y + 14, kValue, fps);
}

// Short instructions shown when no node is selected.
void DrawNoSelectionHint(Cursor& c) {
    c.y += 16;
    Text(SANS, 14, c.x, c.y, kValue, "No node selected");
    c.y += 26;

    const char* hints[][2] = {
        { "Click",       "inspect a node" },
        { "Shift+Click", "route to a second node" },
        { "/",           "search by ID" },
    };

    for (int i = 0; i < 3; ++i) {
        float keyWidth = KeyCombo(c.x, c.y, hints[i][0]);
        Text(SANS, 13, c.x + keyWidth + 8, c.y + 2, kSlate, hints[i][1]);
        c.y += 28;
    }
}

// Details of the selected source node A.
void DrawCurrentNode(Cursor& c, const Node* node) {
    Section(c, "CURRENT NODE", "A", false);

    // Red dot, "ID" label, and the node ID aligned to the right.
    DrawCircle(static_cast<int>(c.x) + 3, static_cast<int>(c.y) + 9, 4.0f, kAmber);
    Text(SANS, 13, c.x + 12, c.y + 1, kSlate, "ID");

    char id[40];
    std::snprintf(id, sizeof(id), "%.28s", node->id.c_str());
    TextRight(MONO_MED, 13, c.right, c.y + 1, kAmber, id);
    c.y += kRowH;

    Row(c, "Position",        kValue, nullptr, "%.1f  %.1f  %.1f",
        node->pos.x, node->pos.y, node->pos.z);
    Row(c, "Neighbours",      kValue, nullptr, "%d", AppDistinctNeighbors(node));
    Row(c, "Degree out / in", kValue, nullptr, "%d / %d", node->out.size, node->in.size);
}

// List of outgoing neighbours with their edge latency.
void DrawNeighborList(Cursor& c, const Node* node) {
    char note[24];
    std::snprintf(note, sizeof(note), "%d total", AppDistinctNeighbors(node));
    Section(c, "NEIGHBOUR NODES", note);

    const int kMaxNeighbors = 8;
    int shown = 0;

    for (int i = 0; i < node->out.size && shown < kMaxNeighbors; ++i) {
        const Edge& edge = node->out.data[i];

        // The row grows a background bar smoothly while the mouse is over it.
        Rectangle row{ c.x - 6, c.y - 2, c.right - c.x + 12, 24 };
        bool hovered = MouseIn(row);

        float target = hovered ? 1.0f : 0.0f;
        g_linkHover[shown] = Approach(g_linkHover[shown], target, 16.0f);
        float hoverAmount = g_linkHover[shown];

        if (hoverAmount > 0.01f) {
            unsigned char backgroundAlpha = static_cast<unsigned char>(20 * hoverAmount);
            RoundRect(row, 4, Color{ 100, 130, 180, backgroundAlpha });

            DrawRectangle(static_cast<int>(row.x), static_cast<int>(row.y) + 5, 2, 14,
                          Alpha(kAmber, hoverAmount));
        }

        float nudge = 2.0f * hoverAmount;
        const char* arrow = edge.undirectedLink ? "↔" : "→";
        Text(MONO, 12, c.x + nudge, c.y + 3, kSlateDim, arrow);

        char id[32];
        std::snprintf(id, sizeof(id), "%.22s", edge.to->id.c_str());
        Text(MONO, 12, c.x + 18 + nudge, c.y + 3, hovered ? kValue : kSlate, id);

        // Latency pill on the right.
        char ms[24];
        std::snprintf(ms, sizeof(ms), "%.1f ms", edge.weight);
        float textWidth = TextW(MONO, 11, ms);
        Rectangle pill{ c.right - textWidth - 14, c.y + 1, textWidth + 14, 18 };

        unsigned char fillAlpha = static_cast<unsigned char>(20 + 15 * hoverAmount);
        unsigned char lineAlpha = static_cast<unsigned char>(50 + 40 * hoverAmount);
        RoundRect(pill, 9, Color{ 100, 130, 200, fillAlpha });
        RoundRectLine(pill, 9, Color{ 80, 110, 180, lineAlpha });

        Text(MONO, 11, pill.x + 7, pill.y + 3, hovered ? kValue : kSlate, ms);

        c.y += 26;
        shown++;
    }

    // Fade any animation state left over from rows that are no longer shown.
    for (int i = shown; i < kMaxNeighbors; ++i) g_linkHover[i] = 0;

    if (node->out.size > shown) {
        TextF(MONO, 11, c.x, c.y + 2, kSlateDim, "+ %d more", node->out.size - shown);
        c.y += 20;
    } else if (node->out.size == 0) {
        Text(SANS, 13, c.x, c.y + 1, kSlateDim, "No outgoing neighbours.");
        c.y += kRowH;
    }
}

// Timings for the most recent selection operations.
void DrawTimingSection(Cursor& c, const AppState& s) {
    Section(c, "RESULT TIMING", nullptr);

    Row(c, "BFS time", kCyan, nullptr, "%s", Duration(s.m.bfsUs * 1000.0));

    if (s.m.hasLookup) {
        Row(c, "Hash lookup", kCyan, nullptr, "%s", Duration(s.m.lookupNs));
    }
    if (s.m.hasPick) {
        Row(c, "Ray cast", kValue, nullptr, "%s", Duration(s.m.pickUs * 1000.0));
    }
    if (s.b != nullptr && s.path.found) {
        Row(c, "Dijkstra", kCyan, nullptr, "%s", Duration(s.m.dijkstraUs * 1000.0));
    }
}

// Route summary, shown only when a target node B is selected.
void DrawRouteSection(Cursor& c, const AppState& s) {
    if (s.b == nullptr) return;

    Section(c, "ROUTE", "Dijkstra");

    // Target node B: hollow magenta dot, "Target B", and its ID.
    DrawCircleLines(static_cast<int>(c.x) + 3, static_cast<int>(c.y) + 9, 3.0f, kTargetB);
    Text(SANS, 13, c.x + 12, c.y + 1, kSlate, "Target B");

    char targetId[40];
    std::snprintf(targetId, sizeof(targetId), "%.26s", s.b->id.c_str());
    TextRight(MONO, 13, c.right, c.y + 1, kValue, targetId);
    c.y += kRowH;

    if (!s.path.found) {
        Row(c, "Result", kAlert, nullptr, "no route");
        Text(SANS, 12, c.x, c.y + 1, kSlateDim,
             "B is unreachable from A — different");
        c.y += 18;
        Text(SANS, 12, c.x, c.y + 1, kSlateDim,
             "component or arc direction.");
        c.y += 20;
        return;
    }

    Row(c, "Total latency", kAmber, "ms", "%.2f", s.path.totalWeight);
    Row(c, "Hops",          kValue, nullptr, "%d", s.path.length - 1);
    Row(c, "Search time",   kValue, nullptr, "%s", Duration(s.m.dijkstraUs * 1000.0));

    // Path node IDs separated by arrows, wrapping onto extra lines when needed.
    c.y += 6;
    float x = c.x;

    int shownCount = s.path.length;
    if (shownCount > 14) shownCount = 14;

    const float separatorWidth = TextW(MONO, 11, " › ");

    for (int i = 0; i < shownCount; ++i) {
        char token[24];
        std::snprintf(token, sizeof(token), "%.14s",
                      s.graph.nodes.data[s.path.nodes[i]]->id.c_str());

        float tokenWidth = TextW(MONO, 11, token);
        if (i > 0) tokenWidth += separatorWidth;

        // Wrap to a new line if this token would cross the right edge.
        if (x + tokenWidth > c.right && x > c.x) {
            x = c.x;
            c.y += 18;
        }

        if (i > 0 && x > c.x) {
            Text(MONO, 11, x, c.y, kSlateDim, " › ");
            x += separatorWidth;
        }

        Text(MONO, 11, x, c.y, kAmber, token);
        x += TextW(MONO, 11, token);
    }

    if (s.path.length > shownCount) {
        Text(MONO, 11, x, c.y, kSlateDim, " › …");
    }
    c.y += 20;
}

void DrawSelectionPanel(const AppState& s, UiRect r) {
    PanelChrome(r, "SELECTION & ROUTE");
    DrawFpsCounter(r);

    // Keep panel contents inside the panel below the title strip.
    BeginScissorMode(static_cast<int>(r.x),
                     static_cast<int>(r.y) + kHeaderH + 1,
                     static_cast<int>(r.w),
                     static_cast<int>(r.h) - kHeaderH - 1);

    Cursor c{ r.x + kPad, r.x + r.w - kPad, r.y + kHeaderH };

    if (s.a == nullptr) {
        DrawNoSelectionHint(c);

        EndScissorMode();
        g_contentH[1] = c.y + 6 - r.y;
        for (int i = 0; i < 8; ++i) g_linkHover[i] = 0;
        return;
    }

    DrawCurrentNode(c, s.a);
    DrawNeighborList(c, s.a);
    DrawTimingSection(c, s);
    DrawRouteSection(c, s);

    EndScissorMode();
    g_contentH[1] = c.y + 6 - r.y;
}

// -------------------------------------------------------------------------------------
// Bottom dock (floating pill with keycaps)
// -------------------------------------------------------------------------------------
struct DockItem { const char* keys; const char* label; };
const DockItem kDock[] = {        // ordered by priority; tail items drop first
    { "Click",       "select" },
    { "Shift+Click", "route" },
    { "/",           "search" },
    { "H",           "help" },
    { "Drag",        "orbit" },
    { "Scroll",      "zoom" },
    { "RMB",         "pan" },
    { "C",           "colours" },
    { "T",           "labels" },
};
const int kDockCount = sizeof(kDock) / sizeof(kDock[0]);
const float kDockH = 38.0f, kDockGap = 18.0f, kDockPadX = 14.0f;

float ComboWidth(const char* spec) {
    // Measure the same keycaps as KeyCombo, without drawing them.
    std::string text = spec;
    float width = 0.0f;

    size_t keyStart = 0;
    bool firstKey = true;

    while (keyStart <= text.size()) {
        size_t keyEnd = text.find('+', keyStart);
        if (keyEnd == std::string::npos) keyEnd = text.size();

        std::string key = text.substr(keyStart, keyEnd - keyStart);

        if (!firstKey) {
            width += TextW(MONO, 11, "+") + 4;
        }
        firstKey = false;

        float textWidth = TextW(MONO_MED, 11, key.c_str());
        float keyWidth = textWidth + 12;
        if (keyWidth < 20) keyWidth = 20;
        width += keyWidth + 2;

        if (keyEnd == text.size()) break;
        keyStart = keyEnd + 1;
    }

    return width;
}

float DockItemWidth(int i) {
    return ComboWidth(kDock[i].keys) + 4 + TextW(SANS, 12, kDock[i].label);
}

// How many dock items fit between the side panels, and the resulting pill width.
int DockFit(int sw, float* outW) {
    float avail = static_cast<float>(sw) - 2.0f * (kPanelW + 30.0f);
    if (avail < 260.0f) avail = static_cast<float>(sw) - 40.0f;
    float w = kDockPadX * 2;
    int n = 0;
    for (int i = 0; i < kDockCount; ++i) {
        float add = DockItemWidth(i) + (n ? kDockGap : 0);
        if (w + add > avail) break;
        w += add;
        ++n;
    }
    *outW = w;
    return n;
}

void DrawDock(UiRect r, int count) {
    Rectangle rect{ r.x, r.y, r.w, r.h };
    Glass(rect, r.h * 0.5f, kSurface);
    float x = r.x + kDockPadX;
    float y = r.y + (r.h - 20.0f) * 0.5f;
    for (int i = 0; i < count; ++i) {
        if (i) {
            DrawCircle(static_cast<int>(x + kDockGap * 0.5f - 1), static_cast<int>(r.y + r.h * 0.5f),
                       1.2f, Color{ 255, 255, 255, 40 });
            x += kDockGap;
        }
        x += KeyCombo(x, y, kDock[i].keys) + 4;
        Text(SANS, 12, x, y + 3, kSlate, kDock[i].label);
        x += TextW(SANS, 12, kDock[i].label);
    }
}

// -------------------------------------------------------------------------------------
// Search overlay (centred at top)
// -------------------------------------------------------------------------------------
void DrawSearch(const AppState& s, int sw) {
    const SearchBox& b = s.search;
    const float w = 480, inputH = 46, rowH = 28;
    const float h = inputH + (b.suggestionCount ? b.suggestionCount * rowH + 8 : 0);
    const float bx = std::floor((sw - w) * 0.5f), by = 16;
    Rectangle rect{ bx, by, w, h };
    Glass(rect, 8, kSurfaceHi);
    Reticles(rect);

    // Slot chip (A = amber, B = target colour)
    Color slotCol = b.slot == 0 ? kAmber : kTargetB;
    const char* slotLabel = b.slot == 0 ? "A" : "B";
    Rectangle chip{ bx + 12, by + 12, 26, 22 };
    RoundRect(chip, 5, Alpha(slotCol, 0.14f));
    RoundRectLine(chip, 5, Alpha(slotCol, 0.55f));
    Text(MONO_MED, 13, chip.x + 9, chip.y + 4, slotCol, slotLabel);

    // Typed text + blinking caret
    float tx = chip.x + chip.width + 12;
    Text(MONO, 15, tx, by + 15, kValue, b.text);
    float caretX = tx + TextW(MONO, 15, b.text) + 2;
    float blink = 0.5f + 0.5f * std::cos(static_cast<float>(GetTime()) * 6.0f);
    DrawRectangle(static_cast<int>(caretX), static_cast<int>(by) + 13, 1, 20, Alpha(slotCol, blink));
    if (b.text[0] == '\0') Text(SANS, 14, caretX + 6, by + 15, kSlateDim, "Search node ID…");

    TextRight(MONO, 11, bx + w - 14, by + 17, kSlateDim, "O(1) lookup");

    if (b.suggestionCount) {
        HLine(bx + 1, bx + w - 1, by + inputH, kDivider);
        for (int i = 0; i < b.suggestionCount; ++i) {
            float sy = by + inputH + 4 + i * rowH;
            bool hi = i == b.highlighted;
            if (hi) {
                RoundRect({ bx + 6, sy, w - 12, rowH - 2 }, 4, Color{ 255, 255, 255, 14 });
                DrawRectangle(static_cast<int>(bx) + 6, static_cast<int>(sy) + 7, 2, 12, slotCol);
            }
            TextF(MONO, 13, bx + 18, sy + 6, hi ? kValue : kSlate, "%.52s",
                  b.suggestions[i]->id.c_str());
            if (hi) TextRight(MONO, 11, bx + w - 16, sy + 7, kSlateDim, "Enter");
        }
    }

    // Hint row under the box, with keycaps
    float hx = bx + 2, hy = by + h + 10;
    const char* hints[][2] = { { "Enter", "select" }, { "Tab", "A / B" },
                               { "↑,↓", "move" }, { "Esc", "close" } };
    for (int i = 0; i < 4; ++i) {
        hx += KeyCombo(hx, hy, hints[i][0], 10) + 6;
        Text(SANS, 12, hx - 2, hy + 2, kSlate, hints[i][1]);
        hx += TextW(SANS, 12, hints[i][1]) + 14;
    }
}

// -------------------------------------------------------------------------------------
// Overlay helper (dim background + centred glass panel)
// -------------------------------------------------------------------------------------
UiRect DrawOverlayBox(int sw, int sh, int w, int h, const char* title, const char* closeKey) {
    DrawRectangle(0, 0, sw, sh, Color{ 200, 210, 230, 160 });
    UiRect r = { std::floor((sw - w) * 0.5f), std::floor((sh - h) * 0.5f),
                 static_cast<float>(w), static_cast<float>(h) };
    Rectangle rect{ r.x, r.y, r.w, r.h };
    Glass(rect, 8, kSurfaceHi);
    Reticles(rect);
    DrawRectangle(static_cast<int>(r.x) + kPad + 2, static_cast<int>(r.y) + 17, 4, 4, kSlate);
    Text(SANS_MED, 12, r.x + kPad + 14, r.y + 13, kValue, title);
    float cw = ComboWidth(closeKey);
    float cx = r.x + r.w - kPad - cw - TextW(SANS, 12, "close") - 6;
    cx += KeyCombo(cx, r.y + 10, closeKey) + 6;
    Text(SANS, 12, cx - 2, r.y + 13, kSlate, "close");
    HLine(r.x + 1, r.x + r.w - 1, r.y + kHeaderH, kDivider);
    return r;
}

// -------------------------------------------------------------------------------------
// Controls / help overlay
// -------------------------------------------------------------------------------------
void DrawHelp(int sw, int sh) {
    const char* rows[][2] = {
        { "Click",        "Select source A — highlights the k-hop ring" },
        { "Shift+Click",  "Select target B — runs Dijkstra route" },
        { "Drag",         "Orbit camera" },
        { "RMB,MMB",      "Drag to pan camera" },
        { "Scroll",       "Zoom in / out" },
        { "Esc",          "Clear selection (or click empty space)" },
        { "↑,↓,1–9",      "Change hop radius k" },
        { "D",            "Cycle direction: both / out / in" },
        { "/,Ctrl+F",     "Search node by ID — O(1) hash lookup" },
        { "C",            "Colour nodes by connected component" },
        { "T",            "Toggle node labels" },
        { "G",            "Toggle globe wireframe (geo datasets)" },
        { "F,Home",       "Focus selected node / reset view" },
        { "Del",          "Remove selected node (hash-table demo)" },
        { "F5",           "Reload dataset file" },
        { "L",            "Show load report" },
        { "F12",          "Save screenshot" },
        { "Drop",         "Drag a .txt onto the window to open it" },
    };
    const int n = sizeof(rows) / sizeof(rows[0]);
    const int rowH = 27;
    UiRect r = DrawOverlayBox(sw, sh, 620, kHeaderH + 16 + n * rowH + 12, "CONTROLS", "H");
    float x = r.x + kPad + 2, y = r.y + kHeaderH + 14;
    const float descX = x + 190;
    for (int i = 0; i < n; ++i) {
        if (i) HLine(x, r.x + r.w - kPad - 2, y - 4, Color{ 0, 0, 0, 12 });
        KeyCombo(x, y, rows[i][0]);
        Text(SANS, 13, descX, y + 2, kSlate, rows[i][1]);
        y += rowH;
    }
}

// -------------------------------------------------------------------------------------
// Load-report overlay
// -------------------------------------------------------------------------------------
void DrawReport(const AppState& s, int sw, int sh) {
    UiRect r = DrawOverlayBox(sw, sh, 820, 520, "LOAD REPORT", "L");
    const LoadReport& rep = s.report;
    float x = r.x + kPad + 2, y = r.y + kHeaderH + 16;

    // Metric grid: 5 columns × 2 rows of label-over-value cells.
    struct Cell { const char* label; int value; bool bad; };
    const Cell cells[] = {
        { "LINES",     rep.linesRead,        false },
        { "NODES",     rep.nodesLoaded,      false },
        { "EDGES",     rep.edgesLoaded,      false },
        { "DUP NODES", rep.duplicateNodes,   rep.duplicateNodes > 0 },
        { "MALFORMED", rep.malformedLines,   rep.malformedLines > 0 },
        { "UNKNOWN",   rep.missingEndpoints, rep.missingEndpoints > 0 },
        { "SELF-LOOPS", rep.selfLoops,       rep.selfLoops > 0 },
        { "REDUNDANT", rep.redundantEdges,   false },
        { "BAD WEIGHT", rep.badWeights,      rep.badWeights > 0 },
        { "AUTO-PLACED", rep.autoPlaced,     false },
    };
    const float cellW = (r.w - 2 * (kPad + 2)) / 5.0f;
    for (int i = 0; i < 10; ++i) {
        float cx = x + (i % 5) * cellW, cy = y + (i / 5) * 46;
        if (i % 5) VLine(cx - 10, cy, cy + 36, kDivider);
        Text(SANS_MED, 10, cx, cy, kSlateDim, cells[i].label);
        Text(MONO, 16, cx, cy + 15, cells[i].bad ? kAlert : kValue, Group(cells[i].value));
    }
    y += 100;
    HLine(r.x + 1, r.x + r.w - 1, y, kDivider);
    y += 14;

    if (rep.messages.size == 0) {
        Text(SANS, 13, x, y, kSlate, "All lines parsed without issues.");
        return;
    }
    const int maxRows = 15;
    for (int i = 0; i < rep.messages.size && i < maxRows; ++i) {
        TextF(MONO, 11, x, y + 1, kSlateDim, "L%-5d", rep.messages.data[i].line);
        TextF(MONO, 12, x + 60, y, Color{ 226, 232, 240, 255 }, "%.92s", rep.messages.data[i].text);
        y += 22;
    }
    if (rep.messages.size > maxRows)
        TextF(MONO, 11, x, y + 6, kSlateDim, "… %d more  (first %d problems stored)",
              rep.messages.size - maxRows, kMaxStoredMessages);
}

// Animated panel height that hugs content, clamped to the available height.
float PanelHeight(int panelIndex, float maxHeight) {
    float height = g_panelH[panelIndex];
    if (height <= 0.0f) height = maxHeight;
    if (height > maxHeight) height = maxHeight;

    float minHeight = kHeaderH + 40.0f;
    if (height < minHeight) height = minHeight;

    return height;
}

// Smoothly move both panel heights toward the height their contents need.
void AdvancePanelAnimations(int screenHeight) {
    float maxHeight = MaxPanelHeight(screenHeight);

    for (int i = 0; i < 2; ++i) {
        float target = (g_contentH[i] > 0.0f) ? g_contentH[i] : maxHeight;
        if (target > maxHeight) target = maxHeight;

        if (g_panelH[i] <= 0.0f) g_panelH[i] = target;
        else g_panelH[i] = Approach(g_panelH[i], target, 14.0f);
    }
}

}  // namespace

// =====================================================================================
// Public API
// =====================================================================================

UiLayout UiComputeLayout(int screenWidth, int screenHeight) {
    UiLayout layout;
    float maxPanelHeight = MaxPanelHeight(screenHeight);

    layout.left = UiRect{ 14, 14, kPanelW, PanelHeight(0, maxPanelHeight) };
    layout.right = UiRect{ static_cast<float>(screenWidth) - kPanelW - 14, 14,
                           kPanelW, PanelHeight(1, maxPanelHeight) };

    float dockWidth = 0.0f;
    DockFit(screenWidth, &dockWidth);
    layout.bottom = UiRect{
        std::floor((screenWidth - dockWidth) * 0.5f),
        static_cast<float>(screenHeight) - kDockH - 14,
        dockWidth,
        kDockH
    };

    return layout;
}

static bool Inside(UiRect r, float x, float y) {
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

bool UiPointOverPanel(const AppState& s, float x, float y, int sw, int sh) {
    if (s.showHelp || s.showReport) return true;
    UiLayout l = UiComputeLayout(sw, sh);
    bool panels = s.graph.nodes.size > 0 && (Inside(l.left, x, y) || Inside(l.right, x, y));
    return panels || Inside(l.bottom, x, y);
}

void DrawEmptyState(int screenWidth, int screenHeight) {
    const char* title = "Drop a dataset onto this window";
    float titleY = screenHeight * 0.5f - 40.0f;
    float titleX = (screenWidth - TextW(SANS_MED, 22, title)) * 0.5f;
    Text(SANS_MED, 22, titleX, titleY, kValue, title);

    const char* example1 = "netviz data/sample_network.txt";
    const char* example2 = "netviz --synthetic 1000 42";

    float exampleX = (screenWidth - TextW(MONO, 13, example1)) * 0.5f;
    Text(MONO, 13, exampleX, titleY + 44, kSlate, example1);
    Text(MONO, 13, exampleX, titleY + 66, kSlate, example2);
    Text(MONO, 13, exampleX - 18, titleY + 44, kSlateDim, "$");
    Text(MONO, 13, exampleX - 18, titleY + 66, kSlateDim, "$");
}

void DrawStatusToast(const AppState& s, const UiLayout& layout, int screenWidth) {
    if (s.now >= s.statusUntil) return;

    float textWidth = TextW(SANS, 13, s.status);
    float width = textWidth + 34.0f;
    float height = 28.0f;

    Rectangle box{
        std::floor((screenWidth - width) * 0.5f),
        layout.bottom.y - height - 10.0f,
        width,
        height
    };

    Glass(box, height * 0.5f, kSurfaceHi);
    DrawCircle(static_cast<int>(box.x) + 14,
               static_cast<int>(box.y + height * 0.5f), 2.5f, kCyan);
    Text(SANS, 13, box.x + 24, box.y + 7, kValue, s.status);
}

void UiDraw(const AppState& s) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    AdvancePanelAnimations(screenHeight);
    UiLayout layout = UiComputeLayout(screenWidth, screenHeight);

    if (s.graph.nodes.size == 0) {
        DrawEmptyState(screenWidth, screenHeight);
    } else {
        DrawDatasetPanel(s, layout.left);
        DrawSelectionPanel(s, layout.right);
    }

    float dockWidth = 0.0f;
    int dockItemCount = DockFit(screenWidth, &dockWidth);
    DrawDock(layout.bottom, dockItemCount);
    DrawStatusToast(s, layout, screenWidth);

    if (s.search.active) DrawSearch(s, screenWidth);
    if (s.showHelp)      DrawHelp(screenWidth, screenHeight);
    if (s.showReport)    DrawReport(s, screenWidth, screenHeight);
}

void UiShutdown() {
    for (int i = 0; i < g_fontCount; ++i)
        if (g_fonts[i].custom) UnloadFont(g_fonts[i].font);
    g_fontCount = 0;
}
