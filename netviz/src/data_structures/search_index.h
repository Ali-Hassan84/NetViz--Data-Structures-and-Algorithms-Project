#pragma once
#include "trie.h"
#include "bloom_filter.h"

struct SearchIndex {
    Trie trie;
    BloomFilter bloom;
};

void BuildIndex(SearchIndex& index, const Graph& g);
void IndexFree(SearchIndex& index);
Node* IndexedFind(const SearchIndex& index, const Graph& g, const std::string& key);
