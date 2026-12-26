#include "weighted_search.h"
#include <algorithm>
#include <cmath>
#include <limits>

// use the angle between the two radius vectors to measure surface distance
double SurfaceKm(Vec3 a, Vec3 b) {
    double x = double(a.y) * b.z - double(a.z) * b.y;
    double y = double(a.z) * b.x - double(a.x) * b.z;
    double z = double(a.x) * b.y - double(a.y) * b.x;
    double dot = double(a.x) * b.x + double(a.y) * b.y + double(a.z) * b.z;
    return 6371.0 * std::atan2(std::sqrt(x * x + y * y + z * z), dot);
}

double RouteDistance(const Graph& g, const Node* a, const Node* b) {
    if (g.geo) return SurfaceKm(a->pos, b->pos);
    return std::hypot(double(a->pos.x) - b->pos.x, double(a->pos.y) - b->pos.y, double(a->pos.z) - b->pos.z);
}

// the lowest cost per unit keeps the estimate within every link budget
double RouteScale(const Graph& g) {
    double scale = std::numeric_limits<double>::infinity();
    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* u = g.nodes.data[i];
        for (int j = 0; j < u->out.size; ++j) {
            const Edge& edge = u->out.data[j];
            double length = RouteDistance(g, u, edge.to);
            if (length > 0) scale = std::min(scale, edge.weight / length);
        }
    }
    return std::isfinite(scale) ? scale : 0;
}

PathResult AStar(const Graph& g, const Node* src, const Node* dst, double scale) {
    return SearchPath(g, src, dst, scale);
}
