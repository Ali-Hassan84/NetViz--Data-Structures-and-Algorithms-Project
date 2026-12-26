#pragma once
#include "data_structures/graph.h"
#include "orbit_camera.h"

bool RaySphereIntersect(const PickRay& ray, Vec3 center, float radius, float* tHit);

int PickNode(const Graph& g, const PickRay& ray, float nodeRadius, float minPixelRadius, float fovyDeg,
             int screenH, bool globe = false);
bool GlobeVisible(Vec3 point, Vec3 eye);
