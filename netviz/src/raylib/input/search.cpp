#include "input.h"
#include <cctype>
#include <cstring>

static bool ContainsIgnoreCase(const std::string& text, const char* query) {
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

static void UpdateSuggestions(AppState& s) {
    SearchBox& box = s.search;
    box.suggestionCount = 0;
    box.highlighted = 0;

    if (box.len == 0) return;

    box.possible = BloomMayContain(s.index.bloom, box.text);
    box.suggestionCount = PrefixMatches(s.index.trie, s.graph, box.text, box.suggestions, 6);
    box.prefix = box.suggestionCount > 0;
    if (box.prefix) return;
    // allow a fragment such as york when there are no prefix matches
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

    // discard the key that opened search
    while (GetCharPressed() != 0) {
    }
}

static void SubmitSearch(AppState& s) {
    SearchBox& box = s.search;

    if (box.len == 0) {
        box.active = false;
        return;
    }

    Node* node = IndexedFind(s.index, s.graph, box.text);

    // an exact hash match takes priority over partial matches
    if (node == nullptr && box.suggestionCount > 0) {
        node = box.suggestions[box.highlighted];
    }

    if (node == nullptr) {
        AppSetStatus(s, "No matching node for '%s'", box.text);
        return;
    }

    if (box.slot == 0) {
        AppSelectSource(s, node);
        AppFocus(s, node);
    } else {
        AppSelectTarget(s, node);
    }

    box.active = false;
}

void HandleSearchKeys(AppState& s) {
    SearchBox& box = s.search;
    bool textChanged = false;

    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (c >= 33 && c <= 126 && box.len < 128) {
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
        box.slot = 1 - box.slot;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        SubmitSearch(s);
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        box.active = false;
    }
}
