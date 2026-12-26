#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include "node.h"
#include "hash_functions.h"

// the graph owns the nodes. a bucket only owns its chain
struct HashEntry {
    Node* node;
    uint64_t hash;
    HashEntry* next;
};

struct HashTable {
    HashEntry** buckets = nullptr;
    size_t capacity = 0;
    size_t count = 0;
    HashFn hashFn = nullptr;
    size_t resizeCount = 0;
};

struct HashTableStats {
    size_t count = 0, capacity = 0, resizeCount = 0;
    double loadFactor = 0.0;
    size_t emptyBuckets = 0, usedBuckets = 0;
    size_t maxChain = 0;
    double avgChainUsed = 0.0;
    double avgProbesHit = 0.0;
    size_t histogram[8] = {0};
};

void HashTableInit(HashTable& t, size_t initialCapacity = 16, HashFn fn = HashFnv1a);
void HashTableDestroy(HashTable& t);
bool HashTableInsert(HashTable& t, Node* node);
Node* HashTableFind(const HashTable& t, const std::string& key, int* probes = nullptr);
bool HashTableRemove(HashTable& t, const std::string& key);
void HashTableResize(HashTable& t, size_t newCapacity);
double HashTableLoadFactor(const HashTable& t);
HashTableStats HashTableComputeStats(const HashTable& t);
