#include "layout.h"
#include <algorithm>
#include <cmath>

// longitude zero faces positive z, east points toward positive x
Vec3 GeoToCartesian(double latitudeDeg, double longitudeDeg, float radius) {
    const double degreesToRadians = 3.14159265358979323846 / 180.0;
    double latitude = latitudeDeg * degreesToRadians;
    double longitude = longitudeDeg * degreesToRadians;

    return V3(static_cast<float>(radius * std::cos(latitude) * std::sin(longitude)),
              static_cast<float>(radius * std::sin(latitude)),
              static_cast<float>(radius * std::cos(latitude) * std::cos(longitude)));
}

static Vec3 FibonacciSpherePoint(int i, int m, Vec3 center, float radius) {
    double y = 1.0 - 2.0 * (i + 0.5) / m;
    double ringRadius = std::sqrt(1.0 - y * y);
    double angle = i * 2.39996322972865332;

    return V3(center.x + radius * static_cast<float>(std::cos(angle) * ringRadius),
              center.y + radius * static_cast<float>(y),
              center.z + radius * static_cast<float>(std::sin(angle) * ringRadius));
}

void PlaceAutomaticNodes(Graph& g, DynArray<Node*>& autoNodes, bool geo) {
    if (autoNodes.size == 0) return;

    Vec3 center = V3(0, 0, 0);
    float radius = 100.0f;

    int explicitCount = g.nodes.size - autoNodes.size;

    if (!geo && explicitCount >= 2) {
        for (int i = 0; i < g.nodes.size; ++i) {
            if (g.nodes.data[i]->component != -2) {
                center = V3Add(center, g.nodes.data[i]->pos);
            }
        }
        center = V3Scale(center, 1.0f / explicitCount);

        float maxDistance = 0.0f;
        for (int i = 0; i < g.nodes.size; ++i) {
            if (g.nodes.data[i]->component != -2) {
                maxDistance = std::fmax(maxDistance, V3Dist(g.nodes.data[i]->pos, center));
            }
        }
        if (maxDistance > 0.0f) radius = maxDistance;
    }

    for (int i = 0; i < autoNodes.size; ++i) {
        autoNodes.data[i]->pos = FibonacciSpherePoint(i, autoNodes.size, center, radius);
        autoNodes.data[i]->component = -1;
    }
}

void GraphFitScene(Graph& g) {
    if (g.nodes.size == 0) {
        g.center = V3(0, 0, 0);
        g.scale = 1.0f;
        return;
    }

    Vec3 low = g.nodes.data[0]->pos;
    Vec3 high = low;

    for (int i = 1; i < g.nodes.size; ++i) {
        Vec3 p = g.nodes.data[i]->pos;
        if (p.x < low.x) low.x = p.x;
        if (p.x > high.x) high.x = p.x;
        if (p.y < low.y) low.y = p.y;
        if (p.y > high.y) high.y = p.y;
        if (p.z < low.z) low.z = p.z;
        if (p.z > high.z) high.z = p.z;
    }

    g.center = V3((low.x + high.x) * 0.5f, (low.y + high.y) * 0.5f, (low.z + high.z) * 0.5f);

    // fit the farthest node inside the scene
    float radius = 0.0f;
    for (int i = 0; i < g.nodes.size; ++i) {
        float distance = V3Dist(g.nodes.data[i]->pos, g.center);
        if (distance > radius) radius = distance;
    }

    g.scale = (radius > 1e-9f) ? (100.0f / radius) : 1.0f;

    for (int i = 0; i < g.nodes.size; ++i) {
        Node* node = g.nodes.data[i];
        node->scene = V3Scale(V3Sub(node->pos, g.center), g.scale);
    }
}

void GraphUseGeoScene(Graph& g) {
    g.center = V3(0, 0, 0);
    g.scale = 1.0f;
    g.geo = true;
    for (int i = 0; i < g.nodes.size; ++i) {
        g.nodes.data[i]->scene = g.nodes.data[i]->pos;
    }
}
