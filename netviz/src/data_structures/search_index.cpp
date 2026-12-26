#include "search_index.h"

void BuildIndex(SearchIndex& index, const Graph& g) {
    BuildTrie(index.trie, g);
    BloomInit(index.bloom, g.nodes.size);
    for (int i = 0; i < g.nodes.size; ++i) {
        BloomAdd(index.bloom, g.nodes.data[i]->id);
    }
}

void IndexFree(SearchIndex& index) {
    TrieFree(index.trie);
    BloomFree(index.bloom);
}

Node* IndexedFind(const SearchIndex& index, const Graph& g, const std::string& key) {
    // a possible match still needs an exact lookup
    if (!BloomMayContain(index.bloom, key)) return nullptr;
    return GraphFindNode(g, key);
}
