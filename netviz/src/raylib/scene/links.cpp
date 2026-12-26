#include "scene.h"
#include "arc.h"

namespace scene {
static void Connect(const AppState& s, int u, int v, Color color, float width, bool arrow = false) {
    Arc arc(s.graph.nodes.data[u]->scene, s.graph.nodes.data[v]->scene, Globe(s));
    int steps = 1 + int(arc.angle * 24);
    Vec3 last = arc.a;
    for (int i = 1; i <= steps; ++i) {
        Vec3 next = arc.at(float(i) / steps);
        if (width > 0)
            DrawCylinderEx(ToRaylib(last), ToRaylib(next), width, width, 7, color);
        else
            DrawLine3D(ToRaylib(last), ToRaylib(next), color);
        last = next;
    }
    if (arrow) {
        Vec3 tip = arc.at(.7f);
        Vec3 direction = V3Normalize(V3Sub(tip, arc.at(.65f)));
        float size = std::min(s.nodeRadius, V3Dist(arc.a, arc.b) * .16f);
        DrawCylinderEx(ToRaylib(V3Sub(tip, V3Scale(direction, size))), ToRaylib(tip), size * .45f, 0, 8,
                       color);
    }
}

void DrawLinks(const AppState& s) {
    const Graph& g = s.graph;
    int budget = kMaxHighlightEdges;
    bool hops = s.mode == Mode::Route && s.a && !s.b;
    if (!s.largeMode || hops) {
        for (int u = 0; u < g.nodes.size; ++u) {
            const Node* node = g.nodes.data[u];
            bool inside = hops && s.hopOf[u] >= 0;
            if (s.largeMode && !inside) continue;
            for (int i = 0; i < node->out.size; ++i) {
                const Edge& edge = node->out.data[i];
                int v = edge.to->index;
                if (edge.undirectedLink && u > v) continue;
                bool active = inside && s.hopOf[v] >= 0 && budget > 0;
                if (s.largeMode && !active) continue;
                if (active) --budget;
                Color base = s.mode == Mode::Route ? Color{145, 197, 234, 190} : Color{107, 154, 199, 110};
                float width = g.nodes.size <= 60 ? (active ? .55f : .23f) : 0;
                if (s.mode == Mode::Strong) {
                    base = s.groups.group[u] == s.groups.group[v] ? NodeColor(s, node)
                                                                  : Color{118, 132, 155, 180};
                    if (g.nodes.size <= 60) width = .44f;
                }
                Connect(s, u, v, active ? mint : base, width, !edge.undirectedLink);
            }
        }
    }
    if (s.mode == Mode::Route || s.mode == Mode::Yen || (s.mode == Mode::Flow && s.showWidest)) {
        const auto& path = ActivePath(s);
        for (int i = 1; i < path.length; ++i)
            Connect(s, path.nodes[i - 1], path.nodes[i], mint, s.largeMode ? 0 : .78f);
    } else if (s.mode == Mode::Flow) {
        for (int i = 0; i < s.flow.arcs.size; ++i) {
            const auto& e = s.flow.arcs.data[i];
            if (!e.used && !e.cut) continue;
            float w = e.cut ? .85f + .4f * Pulse(s) : .58f;
            Connect(s, e.from, e.to, e.cut ? red : mint, s.largeMode ? 0 : w, !s.largeMode);
        }
    } else if (s.mode == Mode::Tarjan) {
        Color color = ColorLerp(red, Color{255, 126, 111, 255}, Pulse(s));
        float width = s.cuts.bridges.size > 1500 ? 0 : .65f + .58f * Pulse(s);
        for (int i = 0; i < s.cuts.bridges.size; ++i) {
            Bridge e = s.cuts.bridges.data[i];
            Connect(s, e.from, e.to, color, width);
        }
    } else {
        int count = VisibleLinks(s);
        for (int i = 0; i < count; ++i) {
            Link e = s.forest.links.data[i];
            Connect(s, e.from, e.to, mint, count > 1500 ? 0 : .82f);
        }
    }
}
}
