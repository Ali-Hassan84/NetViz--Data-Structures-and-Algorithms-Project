#include "check.h"
#include "suites.h"
#include "geometry/picking.h"

void TestPicking() {
    SECTION("raycasting: unprojection + sphere picking");
    OrbitCamera cam;
    cam.target = V3(0, 0, 0);
    cam.yaw = 0;
    cam.pitch = 0;
    cam.distance = 100;
    cam.fovyDeg = 90;
    Vec3 pos = OrbitPosition(cam);
    CHECK(Near(pos.z, 100) && Near(pos.x, 0) && Near(pos.y, 0));
    PickRay centre = ScreenPointToRay(cam, 400, 300, 800, 600);
    CHECK(Near(centre.dir.z, -1, 1e-5) && Near(centre.dir.x, 0, 1e-5));
    PickRay right = ScreenPointToRay(cam, 800, 300, 800, 600);
    CHECK(Near(right.dir.x / -right.dir.z, 4.0 / 3.0, 1e-4));
    PickRay top = ScreenPointToRay(cam, 400, 0, 800, 600);
    CHECK(Near(top.dir.y / -top.dir.z, 1.0, 1e-4));

    Graph g;
    GraphInit(g);
    Node* n1 = GraphAddNode(g, "near", V3(0, 0, 10));
    n1->scene = V3(0, 0, 10);
    Node* n2 = GraphAddNode(g, "far", V3(0, 0, -20));
    n2->scene = V3(0, 0, -20);
    Node* n3 = GraphAddNode(g, "side", V3(30, 0, 0));
    n3->scene = V3(30, 0, 0);
    CHECK(PickNode(g, centre, 3.0f, 0.0f, cam.fovyDeg, 600) == n1->index);
    float t;
    CHECK(RaySphereIntersect(centre, V3(0, 0, 10), 3.0f, &t) && Near(t, 87, 1e-3));
    CHECK(!RaySphereIntersect(centre, V3(0, 20, 10), 3.0f, &t));
    CHECK(!RaySphereIntersect(centre, V3(0, 0, 300), 3.0f, &t));
    PickRay offset = ScreenPointToRay(cam, 400 + 40, 300, 800, 600);
    CHECK(PickNode(g, offset, 0.1f, 0.0f, cam.fovyDeg, 600) == -1);
    CHECK(PickNode(g, offset, 0.1f, 60.0f, cam.fovyDeg, 600) >= 0);
    (void)n3;
    GraphDestroy(g);

    OrbitCamera c2;
    float d0 = c2.distance;
    OrbitZoom(c2, 3.0f);
    CHECK(c2.distance < d0);
    OrbitRotate(c2, 0, 100000);
    CHECK(c2.pitch <= 1.5f + 1e-6f);
    Vec3 before = c2.target;
    OrbitPan(c2, 50, 20, 720);
    CHECK(V3Dist(before, c2.target) > 0.1f);
}
