#pragma once
#include "ui.h"

namespace ui {
// charcoal cards with grey type, a green accent for active items and red for warnings
// mint keeps its old name but is now the green accent
constexpr Color panel{30, 30, 33, 252}, edge{52, 52, 57, 255}, ink{222, 222, 224, 255};
constexpr Color soft{144, 144, 150, 255}, mint{82, 206, 72, 255}, red{240, 72, 62, 255};
constexpr Color gold{255, 192, 83, 255}, violet{211, 160, 255, 255};
constexpr float width = 246;
constexpr float margin = 18;
constexpr float left = margin + 16;
constexpr float inner = width - 32;
constexpr float sideHeight = 611;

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
