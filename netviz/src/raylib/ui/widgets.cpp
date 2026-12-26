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
    DrawRectangleRounded(rect, 2 * radius / rect.height, 8, color);
}

void Panel(float x, float y, float w, float h) {
    Box({x, y, w, h}, edge, 14);
    Box({x + 1, y + 1, w - 2, h - 2}, panel, 13);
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
    Box(rect, hover ? edge : active ? Fade(accent, .15f) : Color{23, 39, 58, 255});
    if (active) DrawRectangle(int(x), int(y + 7), 3, 16, accent);
    Text(x + 10, y + 7, label, 15, active ? accent : ink, Medium);
    Right(x + w - 10, y + 8, key, 12, active ? accent : soft);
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
    Box({x - 5, y - 3, w + 10, float(size + 6)}, Color{6, 16, 31, 236}, 4);
    Text(x, y, str, size, color, Medium);
}

void UiShutdown() {
    for (Font& f : fonts) {
        if (f.texture.id && f.texture.id != GetFontDefault().texture.id) UnloadFont(f);
        f = {};
    }
}
