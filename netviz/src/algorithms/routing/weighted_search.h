#pragma once
#include "routing.h"

// dijkstra, a* and yen share the same heap and relaxation step
double RouteDistance(const Graph& g, const Node* a, const Node* b);
PathResult SearchPath(const Graph& g, const Node* src, const Node* dst, double scale,
                      const bool* blocked = nullptr, const bool* blockedExit = nullptr);
