#include "input.h"
#include "geometry/picking.h"
#include "utilities/timer.h"
#include <cmath>

namespace {
const float kClickSlopPixels = 5.0f;
const float kPickMinPixels = 7.0f;

void HandleClick(AppState& s, Vector2 mouse, bool shiftDown) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    PickRay ray = ScreenPointToRay(s.cam, mouse.x, mouse.y, screenWidth, screenHeight);

    double startTime = NowNs();
    int nodeIndex = PickNode(s.graph, ray, s.nodeRadius, kPickMinPixels, s.cam.fovyDeg, screenHeight,
                             s.graph.geo && s.showGlobe);
    s.m.pickUs = (NowNs() - startTime) / 1e3;
    s.m.hasPick = true;

    if (nodeIndex >= 0) {
        Node* node = s.graph.nodes.data[nodeIndex];

        if (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT))
            AppDisableNode(s, node);
        else if (shiftDown)
            AppSelectTarget(s, node);
        else
            AppSelectSource(s, node);
    } else if (!shiftDown) {
        AppClearSelection(s);
    }
}
}

void HandleLeftMouse(AppState& s, Vector2 mouse, Vector2 mouseDelta, bool overUi, bool shiftDown,
                     int screenHeight) {
    bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (pressed && !overUi) {
        s.leftDown = true;
        s.dragDist = 0.0f;
    }

    if (s.leftDown && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        s.dragDist += std::fabs(mouseDelta.x) + std::fabs(mouseDelta.y);

        // ignore small movements during clicks
        if (s.dragDist > kClickSlopPixels) {
            if (shiftDown)
                OrbitPan(s.cam, mouseDelta.x, mouseDelta.y, screenHeight);
            else
                OrbitRotate(s.cam, mouseDelta.x, mouseDelta.y);
        }
    }

    bool released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (s.leftDown && released) {
        if (!overUi && s.dragDist <= kClickSlopPixels) {
            HandleClick(s, mouse, shiftDown);
        }
        s.leftDown = false;
    }
}

void HandlePanAndZoom(AppState& s, Vector2 mouseDelta, bool overUi, int screenHeight) {
    bool panPressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE);
    if (panPressed && !overUi) {
        s.panDown = true;
    }

    bool panHeld = IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE);
    if (s.panDown && panHeld) {
        OrbitPan(s.cam, mouseDelta.x, mouseDelta.y, screenHeight);
    } else {
        s.panDown = false;
    }

    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f && !overUi) {
        OrbitZoom(s.cam, wheel);
    }
}
