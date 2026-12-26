#include "orbit_camera.h"
#include <cmath>

static float ClampValue(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static float TanHalfFieldOfView(float fovyDeg) {
    return std::tan(fovyDeg * 0.5f * 3.14159265f / 180.0f);
}

Vec3 OrbitPosition(const OrbitCamera& camera) {
    float offsetX = camera.distance * std::cos(camera.pitch) * std::sin(camera.yaw);
    float offsetY = camera.distance * std::sin(camera.pitch);
    float offsetZ = camera.distance * std::cos(camera.pitch) * std::cos(camera.yaw);

    return V3Add(camera.target, V3(offsetX, offsetY, offsetZ));
}

Vec3 OrbitForward(const OrbitCamera& camera) {
    return V3Normalize(V3Sub(camera.target, OrbitPosition(camera)));
}

Vec3 OrbitRight(const OrbitCamera& camera) {
    return V3Normalize(V3Cross(OrbitForward(camera), V3(0, 1, 0)));
}

Vec3 OrbitUp(const OrbitCamera& camera) {
    return V3Cross(OrbitRight(camera), OrbitForward(camera));
}

void OrbitRotate(OrbitCamera& camera, float dx, float dy) {
    camera.yaw -= dx * 0.005f;
    camera.pitch = ClampValue(camera.pitch + dy * 0.005f, -1.5f, 1.5f);
}

void OrbitPan(OrbitCamera& camera, float dx, float dy, int screenHeight) {
    int height = (screenHeight > 0) ? screenHeight : 1;

    float worldPerPixel =
        2.0f * camera.distance * TanHalfFieldOfView(camera.fovyDeg) / static_cast<float>(height);

    Vec3 right = OrbitRight(camera);
    Vec3 up = OrbitUp(camera);

    camera.target = V3Sub(camera.target, V3Scale(right, dx * worldPerPixel));
    camera.target = V3Add(camera.target, V3Scale(up, dy * worldPerPixel));
}

void OrbitZoom(OrbitCamera& camera, float wheel) {
    camera.distance = ClampValue(camera.distance * std::pow(0.9f, wheel), 3.0f, 2500.0f);
}

PickRay ScreenPointToRay(const OrbitCamera& camera, float mouseX, float mouseY, int screenWidth,
                         int screenHeight) {
    // screen y grows downward, camera y grows upward
    float ndcX = 2.0f * mouseX / screenWidth - 1.0f;
    float ndcY = 1.0f - 2.0f * mouseY / screenHeight;

    float tanHalfFov = TanHalfFieldOfView(camera.fovyDeg);
    float aspect = static_cast<float>(screenWidth) / static_cast<float>(screenHeight);

    Vec3 rightOffset = V3Scale(OrbitRight(camera), ndcX * tanHalfFov * aspect);
    Vec3 upOffset = V3Scale(OrbitUp(camera), ndcY * tanHalfFov);
    Vec3 direction = V3Add(OrbitForward(camera), V3Add(rightOffset, upOffset));

    PickRay ray;
    ray.origin = OrbitPosition(camera);
    ray.dir = V3Normalize(direction);
    return ray;
}
