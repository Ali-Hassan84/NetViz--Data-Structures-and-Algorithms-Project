// vec3.h - small 3D vector helpers used by the core.
// Kept independent of raylib so the maths can be tested without a window.
#pragma once

#include <cmath>

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

// Create a vector from its three coordinates.
inline Vec3 V3(float x, float y, float z) {
    Vec3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

// Vector addition: (ax+bx, ay+by, az+bz).
inline Vec3 V3Add(Vec3 a, Vec3 b) {
    return V3(a.x + b.x, a.y + b.y, a.z + b.z);
}

// Vector subtraction: (ax-bx, ay-by, az-bz).
inline Vec3 V3Sub(Vec3 a, Vec3 b) {
    return V3(a.x - b.x, a.y - b.y, a.z - b.z);
}

// Multiply every component by the same number.
inline Vec3 V3Scale(Vec3 a, float s) {
    return V3(a.x * s, a.y * s, a.z * s);
}

// Dot product: ax*bx + ay*by + az*bz.
inline float V3Dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Cross product: a vector at right angles to both a and b.
inline Vec3 V3Cross(Vec3 a, Vec3 b) {
    return V3(a.y * b.z - a.z * b.y,
              a.z * b.x - a.x * b.z,
              a.x * b.y - a.y * b.x);
}

// Length (magnitude) of a vector.
inline float V3Length(Vec3 a) {
    return std::sqrt(V3Dot(a, a));
}

// Distance between two points.
inline float V3Dist(Vec3 a, Vec3 b) {
    return V3Length(V3Sub(a, b));
}

// Vector with the same direction but length 1. A zero-length vector stays zero.
inline Vec3 V3Normalize(Vec3 a) {
    float length = V3Length(a);
    if (length > 1e-12f) return V3Scale(a, 1.0f / length);
    return V3(0.0f, 0.0f, 0.0f);
}
