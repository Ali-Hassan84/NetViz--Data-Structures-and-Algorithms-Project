#pragma once
#include "data_structures/graph.h"

Vec3 GeoToCartesian(double latitudeDeg, double longitudeDeg, float radius);
void PlaceAutomaticNodes(Graph& g, DynArray<Node*>& autoNodes, bool geo);

void GraphFitScene(Graph& g);
void GraphUseGeoScene(Graph& g);
