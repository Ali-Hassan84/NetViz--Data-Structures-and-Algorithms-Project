#include "scene.h"
#include "arc.h"
#include "geometry/picking.h"
#include "raylib/ui/ui.h"

using namespace scene;

void RenderLabels(const AppState& s, const Camera3D& cam) {
    Vec3 eye = OrbitPosition(s.cam);
    Vec3 forward = OrbitForward(s.cam);
    auto visible = [&](Vec3 p) {
        return V3Dot(V3Sub(p, eye), forward) > 0 && (!Globe(s) || GlobeVisible(p, eye));
    };
    auto screen = [&](Vec3 p) { return GetWorldToScreen(ToRaylib(p), cam); };
    bool showValues = s.mode == Mode::Flow ? s.showTraffic : s.weights;
    if (showValues && s.mode == Mode::Flow && s.graph.arcCount <= 200 && s.b && !s.showWidest) {
        for (int i = 0; i < s.flow.arcs.size; ++i) {
            const auto& e = s.flow.arcs.data[i];
            if (!e.used && !e.cut) continue;
            Vec3 mid =
                Arc(s.graph.nodes.data[e.from]->scene, s.graph.nodes.data[e.to]->scene, Globe(s)).at(.5f);
            if (visible(mid))
                UiTag(screen(mid), TextFormat("%d/%d", e.used, e.capacity), e.cut ? red : mint, 12);
        }
    } else if (showValues && s.graph.arcCount <= 200) {
        for (int i = 0; i < s.graph.nodes.size; ++i) {
            const Node* u = s.graph.nodes.data[i];
            for (int j = 0; j < u->out.size; ++j) {
                const Edge& e = u->out.data[j];
                if (e.undirectedLink && i > e.to->index) continue;
                Vec3 mid = Arc(u->scene, e.to->scene, Globe(s)).at(.5f);
                if (visible(mid))
                    UiTag(screen(mid),
                          s.mode == Mode::Flow ? TextFormat("%d", e.capacityMbps)
                                               : TextFormat("%.3g", e.weight),
                          blue, 12);
            }
        }
    }

    auto mark = [&](const Node* n, Color color, bool label, bool danger) {
        if (!n || !visible(n->scene)) return;
        Vector2 p = screen(n->scene);
        float depth = V3Dot(V3Sub(n->scene, eye), forward);
        float radius = std::max(5.f, .5f * s.nodeRadius * GetScreenHeight() /
                                         (depth * std::tan(cam.fovy * DEG2RAD * .5f)));
        bool selected = n == s.a || n == s.b;
        float ring = radius * 1.31f + 2;
        if (danger) {
            DrawCircleV(p, ring * (1.35f + .48f * Pulse(s)), Fade(red, .18f + .17f * Pulse(s)));
            ring += 3 + 4 * Pulse(s);
        }
        DrawRing(p, ring, ring + (danger ? 3 : selected ? 2 : 1), 0, 360, 42, color);
        if (label)
            UiTag({p.x, p.y - radius * 1.36f - 16}, TextFormat("%.25s", n->id.c_str()), color,
                  selected ? 15 : 13);
    };
    if (s.graph.nodes.size <= 350) {
        for (int i = 0; i < s.graph.nodes.size; ++i) {
            const Node* n = s.graph.nodes.data[i];
            if (n != s.a && n != s.b && (s.labelsAll || s.graph.nodes.size <= 60))
                mark(n, NodeColor(s, n), s.labelsAll, false);
        }
    }
    if (s.mode == Mode::Route || s.mode == Mode::Yen || (s.mode == Mode::Flow && s.showWidest)) {
        const auto& path = ActivePath(s);
        if (!s.b && !s.labelsAll) {
            for (int i = 1; i < s.khop.count && i <= 50 && s.khop.hops[i] == 1; ++i) {
                const Node* next = s.graph.nodes.data[s.khop.nodes[i]];
                mark(next, NodeColor(s, next), true, false);
            }
        }
        for (int i = 1; i + 1 < path.length && i < 65; ++i)
            mark(s.graph.nodes.data[path.nodes[i]], mint, true, false);
    }
    if (s.a) mark(s.a, NodeColor(s, s.a), true, false);
    if (s.b) mark(s.b, NodeColor(s, s.b), true, false);
    for (int i = 0; i < s.cuts.hubs.size; ++i) {
        const Node* hub = s.graph.nodes.data[s.cuts.hubs.data[i]];
        if (s.largeMode) {
            if (visible(hub->scene)) DrawCircleV(screen(hub->scene), 2 + Pulse(s) * 2, red);
        } else
            mark(hub, red, i < 40, true);
    }
}
