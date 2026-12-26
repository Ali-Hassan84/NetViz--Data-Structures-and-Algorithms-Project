#pragma once
#include <cstdint>
#include "data_structures/graph.h"

void GenerateSyntheticGraph(Graph& g, int nodeCount, uint64_t seed, int avgDegree = 6);
