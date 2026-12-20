#include "picking.h"
#include <cmath>

// Does a ray hit the sphere with centre "center" and radius "radius"?
// The ray direction is a unit vector, so points on the ray are origin + t * direction.
// If it hits, *tHit is the distance along the ray to the first intersection.
bool RaySphereIntersect(const PickRay& ray, Vec3 center, float radius, float* tHit) {
    Vec3 originFromCenter = V3Sub(ray.origin, center);

    // Quadratic equation: t^2 + 2*b*t + c = 0.
    // Its discriminant is b*b - c. A negative discriminant means no hit.
    float b = V3Dot(originFromCenter, ray.dir);
    float c = V3Dot(originFromCenter, originFromCenter) - radius * radius;
    float discriminant = b * b - c;
    if (discriminant < 0.0f) return false;

    float squareRoot = std::sqrt(discriminant);

    // The nearer intersection is -b - sqrt. If it is behind the camera,
    // try the farther one (this also handles a camera inside the sphere).
    float t = -b - squareRoot;
    if (t < 0.0f) {
        t = -b + squareRoot;
        if (t < 0.0f) return false;
    }

    if (tHit != nullptr) *tHit = t;
    return true;
}

// Return the index of the node hit by the ray, or -1 if none was hit.
// Each node's sphere is enlarged to at least minPixelRadius on screen, so
// very small nodes in large graphs remain clickable.
int PickNode(const Graph& g, const PickRay& ray, float nodeRadius,
             float minPixelRadius, float fovyDeg, int screenH) {
    int height = (screenH > 0) ? screenH : 1;

    // World-space size of one screen pixel at distance 1 from the camera.
    float halfFovRadians = fovyDeg * 0.5f * 3.14159265f / 180.0f;
    float anglePerPixel = 2.0f * std::tan(halfFovRadians) / static_cast<float>(height);

    int bestIndex = -1;
    float bestDistance = 1e30f;

    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* node = g.nodes.data[i];

        // Distance along the ray to the point closest to this node.
        Vec3 fromRayToNode = V3Sub(node->scene, ray.origin);
        float distanceAlongRay = V3Dot(fromRayToNode, ray.dir);

        // The node is behind the camera.
        if (distanceAlongRay <= 0.0f) continue;

        // Use the larger of the real radius and the minimum clickable radius.
        float radius = nodeRadius;
        float minimumRadius = distanceAlongRay * anglePerPixel * minPixelRadius;
        if (minimumRadius > radius) radius = minimumRadius;

        float hitDistance = 0.0f;
        if (RaySphereIntersect(ray, node->scene, radius, &hitDistance) &&
            hitDistance < bestDistance) {
            bestDistance = hitDistance;
            bestIndex = i;
        }
    }

    return bestIndex;
}
