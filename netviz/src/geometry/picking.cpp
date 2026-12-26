#include "picking.h"
#include <cmath>

bool RaySphereIntersect(const PickRay& ray, Vec3 center, float radius, float* tHit) {
    Vec3 originFromCenter = V3Sub(ray.origin, center);

    float b = V3Dot(originFromCenter, ray.dir);
    float c = V3Dot(originFromCenter, originFromCenter) - radius * radius;
    float discriminant = b * b - c;
    if (discriminant < 0.0f) return false;

    float squareRoot = std::sqrt(discriminant);

    // try the far intersection if the camera starts inside the sphere
    float t = -b - squareRoot;
    if (t < 0.0f) {
        t = -b + squareRoot;
        if (t < 0.0f) return false;
    }

    if (tHit != nullptr) *tHit = t;
    return true;
}

int PickNode(const Graph& g, const PickRay& ray, float nodeRadius, float minPixelRadius, float fovyDeg,
             int screenH, bool globe) {
    int height = (screenH > 0) ? screenH : 1;

    float halfFovRadians = fovyDeg * 0.5f * 3.14159265f / 180.0f;
    float anglePerPixel = 2.0f * std::tan(halfFovRadians) / static_cast<float>(height);

    int bestIndex = -1;
    float bestDistance = 1e30f;

    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* node = g.nodes.data[i];
        if (globe && !GlobeVisible(node->scene, ray.origin)) continue;

        Vec3 fromRayToNode = V3Sub(node->scene, ray.origin);
        float distanceAlongRay = V3Dot(fromRayToNode, ray.dir);

        if (distanceAlongRay <= 0.0f) continue;

        float radius = nodeRadius;
        // keep distant nodes clickable
        float minimumRadius = distanceAlongRay * anglePerPixel * minPixelRadius;
        if (minimumRadius > radius) radius = minimumRadius;

        float hitDistance = 0.0f;
        if (RaySphereIntersect(ray, node->scene, radius, &hitDistance) && hitDistance < bestDistance) {
            bestDistance = hitDistance;
            bestIndex = i;
        }
    }

    return bestIndex;
}

bool GlobeVisible(Vec3 point, Vec3 eye) {
    Vec3 offset = V3Sub(point, eye);
    PickRay ray{eye, V3Normalize(offset)};
    float hit;
    return !RaySphereIntersect(ray, {}, 98.f, &hit) || hit >= V3Length(offset);
}
