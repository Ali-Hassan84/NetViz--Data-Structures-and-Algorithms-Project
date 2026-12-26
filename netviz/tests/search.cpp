#include "check.h"
#include "suites.h"
#include "data_structures/search_index.h"
#include <algorithm>

void TestSearchIndex() {
    SECTION("case insensitive trie and verified bloom filter matches");
    Graph g;
    GraphInit(g);
    SearchIndex index;
    for (const char* id :
         {"Lab", "LAB", "Library", "LabWest", "LabEast", "Lahore", "Lobby", "London", "Liverpool"})
        GraphAddNode(g, id, {});
    BuildIndex(index, g);
    Node* hits[6]{};
    CHECK(PrefixMatches(index.trie, g, "laB", hits, 6) == 4 && hits[0]->id == "Lab" && hits[1]->id == "LAB");
    CHECK(PrefixMatches(index.trie, g, "l", hits, 6) == 6);
    CHECK(PrefixMatches(index.trie, g, "no", hits, 6) == 0);
    CHECK(!IndexedFind(index, g, "lab"));
    for (int i = 0; i < g.nodes.size; ++i) {
        const Node* n = g.nodes.data[i];
        CHECK(BloomMayContain(index.bloom, n->id) && IndexedFind(index, g, n->id) == n);
    }
    bool rejected = false;
    for (int i = 0; i < 30; ++i) rejected |= !BloomMayContain(index.bloom, std::to_string(i));
    CHECK(rejected);
    // force a false positive and check that the hash table has the last word
    std::fill_n(index.bloom.bits, index.bloom.bitCount / 64, ~uint64_t(0));
    CHECK(BloomMayContain(index.bloom, "absent") && !IndexedFind(index, g, "absent"));
    GraphRemoveNode(g, "Lab");
    BuildIndex(index, g);
    CHECK(!IndexedFind(index, g, "Lab") && IndexedFind(index, g, "Liverpool") == g.nodes.data[0]);
    CHECK(PrefixMatches(index.trie, g, "LAB", hits, 6) == 3 && hits[0]->id == "LAB");
    IndexFree(index);
    GraphDestroy(g);
}
