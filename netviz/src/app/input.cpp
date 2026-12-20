#include "input.h"
#include <cctype>
#include <cmath>
#include <cstring>
#include "raylib.h"
#include "../core/timer.h"
#include "ui.h"

namespace {

const float kClickSlopPixels = 5.0f;     // movement below this is a click, not a drag
const float kPickMinPixels   = 7.0f;     // tiny nodes stay at least this wide for clicking

// -----------------------------------------------------------------------------
// Search box
// -----------------------------------------------------------------------------

// Return true if "text" contains "query", ignoring upper/lower case.
bool ContainsIgnoreCase(const std::string& text, const char* query) {
    size_t queryLength = std::strlen(query);
    if (queryLength == 0) return true;
    if (queryLength > text.size()) return false;

    for (size_t start = 0; start + queryLength <= text.size(); ++start) {
        bool matches = true;

        for (size_t j = 0; j < queryLength; ++j) {
            unsigned char a = static_cast<unsigned char>(text[start + j]);
            unsigned char b = static_cast<unsigned char>(query[j]);
            if (std::tolower(a) != std::tolower(b)) {
                matches = false;
                break;
            }
        }

        if (matches) return true;
    }

    return false;
}

// Fill the drop-down list with the first six node IDs containing the typed text.
void UpdateSuggestions(AppState& s) {
    SearchBox& box = s.search;
    box.suggestionCount = 0;
    box.highlighted = 0;

    if (box.len == 0) return;

    for (int i = 0; i < s.graph.nodes.size && box.suggestionCount < 6; ++i) {
        Node* node = s.graph.nodes.data[i];
        if (ContainsIgnoreCase(node->id, box.text)) {
            box.suggestions[box.suggestionCount] = node;
            box.suggestionCount++;
        }
    }
}

void OpenSearch(AppState& s, int slot) {
    SearchBox& box = s.search;
    box.active = true;
    box.slot = slot;
    box.len = 0;
    box.text[0] = '\0';
    box.suggestionCount = 0;

    // Discard the '/' key that opened the box so it is not typed into it.
    while (GetCharPressed() != 0) {}
}

void SubmitSearch(AppState& s) {
    SearchBox& box = s.search;

    if (box.len == 0) {
        box.active = false;
        return;
    }

    // First try an exact ID lookup through the hash table.
    Node* node = GraphFindNode(s.graph, box.text);

    // If there is no exact match, accept the highlighted suggestion.
    if (node == nullptr && box.suggestionCount > 0) {
        node = box.suggestions[box.highlighted];
    }

    if (node == nullptr) {
        AppSetStatus(s, "No node with id '%s' (hash lookup returned nothing)", box.text);
        return;
    }

    if (box.slot == 0) {
        AppSelectSource(s, node);
        s.cam.target = node->scene;
    } else {
        AppSelectTarget(s, node);
    }

    box.active = false;
}

void HandleSearchKeys(AppState& s) {
    SearchBox& box = s.search;
    bool textChanged = false;

    // Add printable ASCII characters. Maximum ID length in the box is 64.
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (c >= 33 && c <= 126 && box.len < 64) {
            box.text[box.len] = static_cast<char>(c);
            box.len++;
            box.text[box.len] = '\0';
            textChanged = true;
        }
    }

    bool backspace = IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE);
    if (backspace && box.len > 0) {
        box.len--;
        box.text[box.len] = '\0';
        textChanged = true;
    }

    if (textChanged) UpdateSuggestions(s);

    if (IsKeyPressed(KEY_DOWN) && box.suggestionCount > 0) {
        box.highlighted = (box.highlighted + 1) % box.suggestionCount;
    }

    if (IsKeyPressed(KEY_UP) && box.suggestionCount > 0) {
        box.highlighted = (box.highlighted + box.suggestionCount - 1) % box.suggestionCount;
    }

    if (IsKeyPressed(KEY_TAB)) {
        box.slot = 1 - box.slot;               // switch between A and B
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        SubmitSearch(s);
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        box.active = false;
    }
}

// -----------------------------------------------------------------------------
// Keyboard shortcuts
// -----------------------------------------------------------------------------

void HandleHotkeys(AppState& s) {
    bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    // '/' or Ctrl+F opens search and stops processing other shortcuts.
    if (IsKeyPressed(KEY_SLASH) || (ctrlDown && IsKeyPressed(KEY_F))) {
        OpenSearch(s, 0);
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (s.showHelp || s.showReport) {
            s.showHelp = false;
            s.showReport = false;
        } else {
            AppClearSelection(s);
        }
    }

    if (IsKeyPressed(KEY_H) || IsKeyPressed(KEY_F1)) {
        s.showHelp = !s.showHelp;
        s.showReport = false;
    }

    if (IsKeyPressed(KEY_L)) {
        s.showReport = !s.showReport;
        s.showHelp = false;
    }

    if (IsKeyPressed(KEY_C)) {
        s.colorByComponent = !s.colorByComponent;
        AppSetStatus(s, "Component colours %s  (%d components)",
                     s.colorByComponent ? "on" : "off", s.comps.count);
    }

    if (IsKeyPressed(KEY_T)) {
        s.labelsAll = !s.labelsAll;
    }

    if (IsKeyPressed(KEY_G)) {
        s.showGlobe = !s.showGlobe;
    }

    if (IsKeyPressed(KEY_D)) {
        AppCycleDirection(s);
    }

    if (IsKeyPressed(KEY_HOME)) {
        AppResetView(s);
    }

    if (IsKeyPressed(KEY_F) && !ctrlDown && s.a != nullptr) {
        s.cam.target = s.a->scene;
    }

    if (IsKeyPressed(KEY_DELETE) && s.a != nullptr) {
        AppDeleteSelected(s);
    }

    if (IsKeyPressed(KEY_F5)) {
        if (!AppReload(s)) AppSetStatus(s, "Nothing to reload");
    }

    // Hop-radius shortcuts only apply while a node is selected.
    if (s.a != nullptr) {
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) {
            AppSetHops(s, s.k + 1);
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) {
            AppSetHops(s, s.k - 1);
        }

        for (int number = 1; number <= 9; ++number) {
            if (IsKeyPressed(KEY_ZERO + number)) {
                AppSetHops(s, number);
            }
        }
    }
}

// -----------------------------------------------------------------------------
// Mouse clicks and camera movement
// -----------------------------------------------------------------------------

// A click (little mouse movement between press and release) selects a node.
// The pick ray is built once per click; Shift means "choose route target B".
void HandleClick(AppState& s, Vector2 mouse, bool shiftDown) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    PickRay ray = ScreenPointToRay(s.cam, mouse.x, mouse.y, screenWidth, screenHeight);

    double startTime = NowNs();
    int nodeIndex = PickNode(s.graph, ray, s.nodeRadius, kPickMinPixels,
                             s.cam.fovyDeg, screenHeight);
    s.m.pickUs = (NowNs() - startTime) / 1e3;
    s.m.hasPick = true;

    if (nodeIndex >= 0) {
        Node* node = s.graph.nodes.data[nodeIndex];

        if (shiftDown) AppSelectTarget(s, node);
        else           AppSelectSource(s, node);
    } else if (!shiftDown) {
        // Clicking empty space clears the selection (Shift+click keeps it).
        AppClearSelection(s);
    }
}

void HandleLeftMouse(AppState& s, Vector2 mouse, Vector2 mouseDelta,
                     bool overUi, bool shiftDown, int screenHeight) {
    // Start a possible click or drag.
    bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (pressed && !overUi) {
        s.leftDown = true;
        s.dragDist = 0.0f;
    }

    // While held, add up the mouse movement. Past the click threshold the
    // gesture becomes a drag: orbit, or pan when Shift is held.
    if (s.leftDown && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        s.dragDist += std::fabs(mouseDelta.x) + std::fabs(mouseDelta.y);

        if (s.dragDist > kClickSlopPixels) {
            if (shiftDown) OrbitPan(s.cam, mouseDelta.x, mouseDelta.y, screenHeight);
            else           OrbitRotate(s.cam, mouseDelta.x, mouseDelta.y);
        }
    }

    // On release, a small movement counts as a click rather than a drag.
    bool released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (s.leftDown && released) {
        if (s.dragDist <= kClickSlopPixels) {
            HandleClick(s, mouse, shiftDown);
        }
        s.leftDown = false;
    }
}

void HandlePanAndZoom(AppState& s, Vector2 mouseDelta, bool overUi, int screenHeight) {
    // Right or middle mouse button: press anywhere outside a panel to start
    // panning. Panning continues while either button stays held.
    bool panPressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ||
                      IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE);
    if (panPressed && !overUi) {
        s.panDown = true;
    }

    bool panHeld = IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ||
                   IsMouseButtonDown(MOUSE_BUTTON_MIDDLE);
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

void HandleDroppedFile(AppState& s) {
    if (!IsFileDropped()) return;

    FilePathList files = LoadDroppedFiles();
    if (files.count > 0) {
        AppLoadFile(s, files.paths[0]);
    }
    UnloadDroppedFiles(files);
}

}  // namespace

// Called once per frame by main.cpp.
void AppHandleInput(AppState& s) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    s.now = GetTime();

    HandleDroppedFile(s);

    if (s.search.active) HandleSearchKeys(s);
    else                 HandleHotkeys(s);

    Vector2 mouse = GetMousePosition();
    bool overUi = UiPointOverPanel(s, mouse.x, mouse.y, screenWidth, screenHeight);
    bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    Vector2 mouseDelta = GetMouseDelta();

    HandleLeftMouse(s, mouse, mouseDelta, overUi, shiftDown, screenHeight);
    HandlePanAndZoom(s, mouseDelta, overUi, screenHeight);
}
