#pragma once
#include "ui.h"

namespace ui {
constexpr Color panel{14, 26, 42, 247}, edge{39, 59, 80, 255}, ink{230, 241, 255, 255};
constexpr Color soft{147, 170, 197, 255}, mint{80, 235, 193, 255}, red{255, 105, 116, 255};
constexpr Color gold{255, 192, 83, 255}, violet{211, 160, 255, 255};
constexpr float width = 246;
constexpr float margin = 18;
constexpr float left = margin + 16;
constexpr float inner = width - 32;
constexpr float sideHeight = 578;

enum Face { Regular, Medium, Mono };
extern bool enabled;

float Measure(const char* str, int size, Face face = Regular);
void Text(float x, float y, const char* str, int size = 15, Color color = ink, Face face = Regular);
void Right(float x, float y, const char* str, int size = 14, Color color = ink);
void Box(Rectangle rect, Color color, float radius = 7);
void Panel(float x, float y, float w, float h);
void Caption(float x, float y, const char* str);
void Row(float x, float y, const char* label, const char* value, Color color = ink);
bool Button(float x, float y, float w, const char* label, const char* key = "", bool active = false,
            Color accent = mint);
}
