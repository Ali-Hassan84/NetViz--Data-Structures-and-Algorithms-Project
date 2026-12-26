#include "app_state.h"
#include <algorithm>
#include <cmath>

void AppResetView(AppState& s) {
    OrbitCamera camera;
    camera.target = V3(0, 0, 0);
    camera.distance = 338.0f;

    if (s.graph.geo && s.graph.nodes.size > 0) {
        Vec3 sum = V3(0, 0, 0);
        for (int i = 0; i < s.graph.nodes.size; ++i) {
            sum = V3Add(sum, s.graph.nodes.data[i]->scene);
        }

        float length = V3Length(sum);
        if (length > 1e-3f * s.graph.nodes.size) {
            camera.yaw = std::atan2(sum.x, sum.z);

            float pitch = std::asin(sum.y / length);
            if (pitch < -0.9f) pitch = -0.9f;
            if (pitch > 0.9f) pitch = 0.9f;
            camera.pitch = pitch;
        }
    }

    if (!s.graph.geo && s.graph.nodes.size && !s.synthNodes) {
        camera.pitch = camera.yaw = 0;
        camera.distance = 295;
    }
    if (s.graph.geo && s.report.path == examples[0].path) {
        camera.yaw = .69f;
        camera.pitch = .36f;
    }
    s.cam = camera;
}

void AppFocus(AppState& s, const Node* node) {
    if (!node) return;
    if (!s.graph.geo) {
        s.cam.target = node->scene;
        return;
    }
    Vec3 unit = V3Normalize(node->scene);
    s.cam.target = {};
    s.cam.yaw = std::atan2(unit.x, unit.z);
    s.cam.pitch = std::clamp(std::asin(std::clamp(unit.y, -1.f, 1.f)), -1.5f, 1.5f);
}
