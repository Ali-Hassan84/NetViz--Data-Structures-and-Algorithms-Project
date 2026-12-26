#pragma once
#include "graph.h"

struct TrieNode {
    int child = -1, sibling = -1, terminal = -1;
    unsigned char letter = 0;
};

struct Trie {
    DynArray<TrieNode> nodes;
    int* sameName = nullptr;
};

void BuildTrie(Trie& trie, const Graph& g);
void TrieFree(Trie& trie);
int PrefixMatches(const Trie& trie, const Graph& g, const char* prefix, Node** out, int limit);
