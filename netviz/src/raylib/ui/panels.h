#pragma once
#include "widgets.h"

namespace ui {
void Controls(AppState& s);
void Inspector(AppState& s, float sw);
void Overlay(const AppState& s, float sw, float sh);
void Search(const SearchBox& b, float sw);

void PathText(const AppState& s, const PathResult& active, float x);
bool NeedsPair(const AppState& s, float x);
void RoutePanel(AppState& s, float x);
void YenPanel(AppState& s, float x);
void FlowPanel(AppState& s, float x);
void StrongPanel(const AppState& s, float x);
void CriticalPanel(AppState& s, float x);
void ForestPanel(AppState& s, float x);
}
