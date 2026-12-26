#pragma once
#include "vec3.h"

struct OrbitCamera {
    Vec3 target = V3(0, 0, 0);
    float yaw = 0.6f;
    float pitch = 0.35f;
    float distance = 250.0f;
    float fovyDeg = 45.0f;
};

Vec3 OrbitPosition(const OrbitCamera& c);
Vec3 OrbitForward(const OrbitCamera& c);
Vec3 OrbitRight(const OrbitCamera& c);
Vec3 OrbitUp(const OrbitCamera& c);

void OrbitRotate(OrbitCamera& c, float dxPixels, float dyPixels);
void OrbitPan(OrbitCamera& c, float dxPixels, float dyPixels, int screenH);
void OrbitZoom(OrbitCamera& c, float wheelSteps);

struct PickRay {
    Vec3 origin;
    Vec3 dir;
};
PickRay ScreenPointToRay(const OrbitCamera& c, float mx, float my, int screenW, int screenH);
