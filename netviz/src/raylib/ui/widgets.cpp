#include "widgets.h"
#include <cmath>
#include <cstdio>

namespace ui {
bool enabled = true;
static Font fonts[3]{};

static Font FaceFor(Face face) {
    const char* files[] = {"assets/fonts/SpaceGrotesk-Regular.ttf", "assets/fonts/SpaceGrotesk-Medium.ttf",
                           "assets/fonts/JetBrainsMono-Medium.ttf"};
    Font& f = fonts[face];
    if (!f.texture.id) {
        f = FileExists(files[face]) ? LoadFontEx(files[face], 32, nullptr, 0) : GetFontDefault();
        SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    }
    return f;
}

float Measure(const char* str, int size, Face face) {
    return MeasureTextEx(FaceFor(face), str, size * 1.12f, .2f).x;
}

void Text(float x, float y, const char* str, int size, Color color, Face face) {
    DrawTextEx(FaceFor(face), str, {std::round(x), std::round(y)}, size * 1.12f, .2f, color);
}

void Right(float x, float y, const char* str, int size, Color color) {
    Text(x - Measure(str, size, Mono), y, str, size, color, Mono);
}

void Box(Rectangle rect, Color color, float radius) {
    float shortSide = rect.width < rect.height ? rect.width : rect.height;
    if (shortSide <= 0) return;
    if (radius * 2 > shortSide) radius = shortSide / 2;
    DrawRectangleRounded(rect, 2 * radius / shortSide, 8, color);
}

// a soft dark halo that makes the card look raised
static void Shadow(float x, float y, float w, float h, float radius) {
    for (int i = 5; i >= 0; --i) {
        float spread = i * 2.5f;
        Box({x + 4 - spread, y + 6 - spread, w + 2 * spread, h + 2 * spread}, Color{0, 0, 0, 20},
            radius + spread);
    }
}

// the top left and bottom right corners stay tighter than the other two
static void Card(float x, float y, float w, float h, Color color, float big, float small) {
    Box({x, y, w, h}, color, big);
    Box({x, y, w / 2, h / 2}, color, small);
    Box({x + w / 2, y + h / 2, w / 2, h / 2}, color, small);
}

void Panel(float x, float y, float w, float h) {
    Shadow(x, y, w, h, 28);
    Card(x, y, w, h, edge, 28, 10);
    Card(x + 1, y + 1, w - 2, h - 2, panel, 27, 9);
}

void Caption(float x, float y, const char* str) {
    Text(x, y, str, 12, soft, Mono);
}

void Row(float x, float y, const char* label, const char* value, Color color) {
    Text(x, y, label, 15, soft);
    Right(x + inner, y, value, 14, color);
}

bool Button(float x, float y, float w, const char* label, const char* key, bool active, Color accent) {
    Rectangle rect{x, y, w, 30};
    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), rect);
    if (active) {
        // pressed in: a darker face with a thin accent rim
        Box(rect, Fade(accent, .55f), 15);
        Box({x + 1, y + 1, w - 2, 28}, Color{22, 22, 24, 255}, 14);
    } else {
        // raised: a drop shadow under a pill with a light rim
        Box({x + 1, y + 3, w, 30}, Color{0, 0, 0, 110}, 15);
        Box(rect, hover ? Color{74, 74, 80, 255} : Color{56, 56, 61, 255}, 15);
        Box({x + 1, y + 1, w - 2, 28}, hover ? Color{50, 50, 55, 255} : Color{39, 39, 42, 255}, 14);
    }
    Text(x + 14, y + 7, label, 15, active ? accent : ink, Medium);
    Right(x + w - 14, y + 8, key, 12, active ? accent : soft);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
}

using namespace ui;

Color GroupColor(int group) {
    return ColorFromHSV(std::fmod(194 + group * 137.5f, 360.f), .52f, 1);
}

void UiTag(Vector2 center, const char* id, Color color, int size) {
    char str[144];
    std::snprintf(str, sizeof(str), "%.140s", id);
    float w = Measure(str, size, Medium);
    float x = center.x - w * .5f, y = center.y - size * .5f;
    Box({x - 5, y - 3, w + 10, float(size + 6)}, Color{24, 24, 27, 238}, 8);
    Text(x, y, str, size, color, Medium);
}

void UiShutdown() {
    for (Font& f : fonts) {
        if (f.texture.id && f.texture.id != GetFontDefault().texture.id) UnloadFont(f);
        f = {};
    }
}
