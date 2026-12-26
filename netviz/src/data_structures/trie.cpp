#include "trie.h"
#include <cctype>

namespace {
int Child(const DynArray<TrieNode>& trie, int node, unsigned char letter) {
    int i = trie.data[node].child;
    while (i >= 0 && trie.data[i].letter != letter) i = trie.data[i].sibling;
    return i;
}

void Collect(const Trie& trie, const Graph& g, int node, Node** out, int limit, int& found) {
    const TrieNode& entry = trie.nodes.data[node];
    for (int i = entry.terminal; i >= 0 && found < limit; i = trie.sameName[i])
        out[found++] = g.nodes.data[i];
    for (int i = entry.child; i >= 0 && found < limit; i = trie.nodes.data[i].sibling)
        Collect(trie, g, i, out, limit, found);
}
}

void TrieFree(Trie& trie) {
    DynArrayFree(trie.nodes);
    delete[] trie.sameName;
    trie = {};
}

void BuildTrie(Trie& trie, const Graph& g) {
    TrieFree(trie);
    trie.sameName = new int[g.nodes.size];
    DynArrayPush(trie.nodes, TrieNode{});

    // prepend siblings in reverse order to keep suggestions in file order
    for (int i = g.nodes.size - 1; i >= 0; --i) {
        const std::string& id = g.nodes.data[i]->id;
        int node = 0;
        for (unsigned char ch : id) {
            unsigned char letter = std::tolower(ch);
            int next = Child(trie.nodes, node, letter);
            if (next < 0) {
                next = trie.nodes.size;
                TrieNode added;
                added.letter = letter;
                added.sibling = trie.nodes.data[node].child;
                DynArrayPush(trie.nodes, added);
                trie.nodes.data[node].child = next;
            }
            node = next;
        }
        // preserve ids that differ only in case at the same terminal
        trie.sameName[i] = trie.nodes.data[node].terminal;
        trie.nodes.data[node].terminal = i;
    }
}

int PrefixMatches(const Trie& trie, const Graph& g, const char* prefix, Node** out, int limit) {
    if (!prefix || !*prefix || limit <= 0 || !trie.nodes.size) return 0;
    int node = 0;
    for (; *prefix; ++prefix) {
        node = Child(trie.nodes, node, std::tolower(static_cast<unsigned char>(*prefix)));
        if (node < 0) return 0;
    }
    int found = 0;
    Collect(trie, g, node, out, limit, found);
    return found;
}
