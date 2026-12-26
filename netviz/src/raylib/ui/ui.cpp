#include "panels.h"

using namespace ui;

bool UiPointOverPanel(const AppState& s, float x, float y, int sw, int sh) {
    if (s.showHelp || s.showReport || s.showNeighbors || s.search.active) return true;
    return (y < margin + sideHeight && (x < margin + width || x > sw - margin - width)) || y >= sh - 56;
}

void UiDraw(AppState& s) {
    float sw = GetScreenWidth(), sh = GetScreenHeight();
    enabled = !(s.search.active || s.showHelp || s.showReport || s.showNeighbors);
    Controls(s);
    Inspector(s, sw);
    const char* title =
        s.sourceLabel.empty() ? "Drop a network file" : TextFormat("%.32s", s.sourceLabel.c_str());
    Text((sw - Measure(title, 21, Medium)) / 2, 22, title, 21, ink, Medium);
    const char* stats = TextFormat("%d nodes    %lld arcs    %d component%s", s.graph.nodes.size,
                                   s.graph.arcCount, s.comps.count, s.comps.count == 1 ? "" : "s");
    Text((sw - Measure(stats, 13, Mono)) / 2, 50, stats, 13, soft, Mono);
    if (s.now < s.statusUntil) UiTag({sw / 2, sh - 76}, s.status, gold, 15);
    float x = (sw - 726) / 2;
    if (Button(x, sh - 46, 114, "Models", "M", s.models)) s.models = !s.models;
    if (Button(x + 122, sh - 46, 114, "Labels", "T", s.labelsAll)) s.labelsAll = !s.labelsAll;
    bool& labels = s.mode == Mode::Flow ? s.showTraffic : s.weights;
    if (Button(x + 244, sh - 46, 114, s.mode == Mode::Flow ? "Mbps" : "Weights", "W", labels))
        labels = !labels;
    if (Button(x + 366, sh - 46, 114, "Colours", "C", s.colorByComponent))
        s.colorByComponent = !s.colorByComponent;
    if (Button(x + 488, sh - 46, 114, "Report", "L")) s.showReport = true;
    if (Button(x + 610, sh - 46, 114, "Help", "H")) s.showHelp = true;
    if (s.showHelp || s.showReport || s.showNeighbors) Overlay(s, sw, sh);
    if (s.search.active) Search(s.search, sw);
}
