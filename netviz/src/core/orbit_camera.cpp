#include "orbit_camera.h"
#include <cmath>

// Keep value between low and high.
static float ClampValue(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

// tan(field of view / 2). The field of view is stored in degrees.
static float TanHalfFieldOfView(float fovyDeg) {
    return std::tan(fovyDeg * 0.5f * 3.14159265f / 180.0f);
}

// Camera position on a sphere around the target point.
// yaw turns left/right, pitch moves up/down, distance is the sphere radius.
Vec3 OrbitPosition(const OrbitCamera& camera) {
    float offsetX = camera.distance * std::cos(camera.pitch) * std::sin(camera.yaw);
    float offsetY = camera.distance * std::sin(camera.pitch);
    float offsetZ = camera.distance * std::cos(camera.pitch) * std::cos(camera.yaw);

    return V3Add(camera.target, V3(offsetX, offsetY, offsetZ));
}

// Direction the camera is looking, from camera position toward the target.
Vec3 OrbitForward(const OrbitCamera& camera) {
    return V3Normalize(V3Sub(camera.target, OrbitPosition(camera)));
}

// Direction pointing to the camera's right.
Vec3 OrbitRight(const OrbitCamera& camera) {
    return V3Normalize(V3Cross(OrbitForward(camera), V3(0, 1, 0)));
}

// Direction pointing to the camera's up.
Vec3 OrbitUp(const OrbitCamera& camera) {
    return V3Cross(OrbitRight(camera), OrbitForward(camera));
}

void OrbitRotate(OrbitCamera& camera, float dx, float dy) {
    camera.yaw -= dx * 0.005f;                 // drag right -> scene turns right
    camera.pitch = ClampValue(camera.pitch + dy * 0.005f, -1.5f, 1.5f);
}

void OrbitPan(OrbitCamera& camera, float dx, float dy, int screenHeight) {
    int height = (screenHeight > 0) ? screenHeight : 1;

    // How much world distance one screen pixel covers at the target distance.
    float worldPerPixel = 2.0f * camera.distance * TanHalfFieldOfView(camera.fovyDeg)
                          / static_cast<float>(height);

    Vec3 right = OrbitRight(camera);
    Vec3 up = OrbitUp(camera);

    camera.target = V3Sub(camera.target, V3Scale(right, dx * worldPerPixel));
    camera.target = V3Add(camera.target, V3Scale(up, dy * worldPerPixel));
}

void OrbitZoom(OrbitCamera& camera, float wheel) {
    camera.distance = ClampValue(camera.distance * std::pow(0.9f, wheel), 3.0f, 2500.0f);
}

// Convert a 2D screen pixel into a 3D ray starting at the camera.
PickRay ScreenPointToRay(const OrbitCamera& camera, float mouseX, float mouseY,
                         int screenWidth, int screenHeight) {
    // Normalised device coordinates: x from -1 (left) to +1 (right),
    // y from -1 (bottom) to +1 (top).
    float ndcX = 2.0f * mouseX / screenWidth - 1.0f;
    float ndcY = 1.0f - 2.0f * mouseY / screenHeight;

    float tanHalfFov = TanHalfFieldOfView(camera.fovyDeg);
    float aspect = static_cast<float>(screenWidth) / static_cast<float>(screenHeight);

    // Start with the forward direction, then move right/up according to the pixel.
    Vec3 rightOffset = V3Scale(OrbitRight(camera), ndcX * tanHalfFov * aspect);
    Vec3 upOffset = V3Scale(OrbitUp(camera), ndcY * tanHalfFov);
    Vec3 direction = V3Add(OrbitForward(camera), V3Add(rightOffset, upOffset));

    PickRay ray;
    ray.origin = OrbitPosition(camera);
    ray.dir = V3Normalize(direction);
    return ray;
}
