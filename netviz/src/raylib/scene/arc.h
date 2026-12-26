#pragma once
#include "geometry/vec3.h"
#include <algorithm>
#include <cmath>

namespace scene {
// the tangent form of spherical interpolation stays stable near antipodes
struct Arc {
    Vec3 a, b, tangent;
    float angle = 0;

    Arc(Vec3 start, Vec3 end, bool globe) : a(start), b(end) {
        if (!globe) return;
        Vec3 u = V3Normalize(a), v = V3Normalize(b);
        float dot = std::clamp(V3Dot(u, v), -1.f, 1.f);
        angle = std::acos(dot);
        tangent = V3Sub(v, V3Scale(u, dot));
        if (V3Length(tangent) < 1e-5f) tangent = V3Cross(u, std::fabs(u.y) < .9f ? V3(0, 1, 0) : V3(1, 0, 0));
        tangent = V3Normalize(tangent);
    }

    Vec3 at(float t) const {
        if (t >= 1) return b;
        if (angle < .001f) return V3Add(a, V3Scale(V3Sub(b, a), t));
        Vec3 unit = V3Add(V3Scale(a, .01f * std::cos(t * angle)), V3Scale(tangent, std::sin(t * angle)));
        return V3Scale(unit, 100 + 7 * angle * std::sin(3.14159265f * t));
    }
};
}
