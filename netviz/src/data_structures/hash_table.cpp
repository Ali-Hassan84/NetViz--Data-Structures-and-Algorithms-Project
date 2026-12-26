#include "hash_table.h"
#include <cstdio>
#include <cstdlib>

static size_t HashToBucket(uint64_t hash, size_t capacity) {
    // fold the high bits in before masking the bucket index
    uint64_t highBits = hash >> 32;
    uint64_t mixed = hash ^ highBits;
    return static_cast<size_t>(mixed & (capacity - 1));
}

static size_t RoundUpToPowerOfTwo(size_t n) {
    size_t capacity = 8;
    while (capacity < n) capacity = capacity * 2;
    return capacity;
}

static HashEntry** AllocateBuckets(size_t capacity) {
    HashEntry** buckets = static_cast<HashEntry**>(std::calloc(capacity, sizeof(HashEntry*)));
    if (!buckets) {
        std::fprintf(stderr, "fatal: out of memory\n");
        std::abort();
    }
    return buckets;
}

static size_t ChainLength(const HashEntry* first) {
    size_t length = 0;
    for (const HashEntry* entry = first; entry != nullptr; entry = entry->next) {
        ++length;
    }
    return length;
}

void HashTableInit(HashTable& t, size_t initialCapacity, HashFn fn) {
    t.capacity = RoundUpToPowerOfTwo(initialCapacity);
    t.buckets = AllocateBuckets(t.capacity);
    t.count = 0;
    t.hashFn = (fn != nullptr) ? fn : HashFnv1a;
    t.resizeCount = 0;
}

void HashTableDestroy(HashTable& t) {
    for (size_t i = 0; i < t.capacity; ++i) {
        HashEntry* entry = t.buckets[i];
        while (entry != nullptr) {
            HashEntry* next = entry->next;
            delete entry;
            entry = next;
        }
    }
    std::free(t.buckets);
    t.buckets = nullptr;
    t.capacity = 0;
    t.count = 0;
}

void HashTableResize(HashTable& t, size_t newCapacity) {
    newCapacity = RoundUpToPowerOfTwo(newCapacity);
    if (newCapacity == t.capacity) return;

    // reuse the stored hashes when the bucket count changes
    HashEntry** newBuckets = AllocateBuckets(newCapacity);

    for (size_t oldBucket = 0; oldBucket < t.capacity; ++oldBucket) {
        HashEntry* entry = t.buckets[oldBucket];
        while (entry != nullptr) {
            // save the rest of this chain before changing the current entry
            HashEntry* next = entry->next;

            size_t newBucket = HashToBucket(entry->hash, newCapacity);
            entry->next = newBuckets[newBucket];
            newBuckets[newBucket] = entry;

            entry = next;
        }
    }

    std::free(t.buckets);
    t.buckets = newBuckets;
    t.capacity = newCapacity;
    t.resizeCount++;
}

bool HashTableInsert(HashTable& t, Node* node) {
    uint64_t hash = t.hashFn(node->id);
    size_t bucket = HashToBucket(hash, t.capacity);

    for (HashEntry* entry = t.buckets[bucket]; entry != nullptr; entry = entry->next) {
        if (entry->hash == hash && entry->node->id == node->id) {
            return false;
        }
    }

    HashEntry* newEntry = new HashEntry();
    newEntry->node = node;
    newEntry->hash = hash;
    newEntry->next = t.buckets[bucket];
    t.buckets[bucket] = newEntry;
    t.count++;

    // grow after the table passes three quarters full
    if (t.count * 4 > t.capacity * 3) {
        HashTableResize(t, t.capacity * 2);
    }

    return true;
}

Node* HashTableFind(const HashTable& t, const std::string& key, int* probes) {
    uint64_t hash = t.hashFn(key);
    size_t bucket = HashToBucket(hash, t.capacity);
    int comparisons = 0;

    for (HashEntry* entry = t.buckets[bucket]; entry != nullptr; entry = entry->next) {
        comparisons++;
        if (entry->hash == hash && entry->node->id == key) {
            if (probes != nullptr) *probes = comparisons;
            return entry->node;
        }
    }

    if (probes != nullptr) *probes = comparisons;
    return nullptr;
}

bool HashTableRemove(HashTable& t, const std::string& key) {
    uint64_t hash = t.hashFn(key);
    size_t bucket = HashToBucket(hash, t.capacity);

    HashEntry* previous = nullptr;
    HashEntry* current = t.buckets[bucket];

    while (current != nullptr) {
        HashEntry* next = current->next;

        if (current->hash == hash && current->node->id == key) {
            if (previous == nullptr) {
                t.buckets[bucket] = next;
            } else {
                previous->next = next;
            }

            delete current;
            t.count--;
            return true;
        }

        previous = current;
        current = next;
    }

    return false;
}

double HashTableLoadFactor(const HashTable& t) {
    if (t.capacity == 0) return 0.0;
    return static_cast<double>(t.count) / static_cast<double>(t.capacity);
}

HashTableStats HashTableComputeStats(const HashTable& t) {
    HashTableStats stats;
    stats.count = t.count;
    stats.capacity = t.capacity;
    stats.resizeCount = t.resizeCount;
    stats.loadFactor = HashTableLoadFactor(t);

    double totalComparisons = 0.0;

    for (size_t i = 0; i < t.capacity; ++i) {
        size_t length = ChainLength(t.buckets[i]);

        if (length == 0)
            stats.emptyBuckets++;
        else
            stats.usedBuckets++;

        if (length > stats.maxChain) stats.maxChain = length;

        if (length < 7)
            stats.histogram[length]++;
        else
            stats.histogram[7]++;

        // a chain of length n takes 1 + 2 + ... + n probes to find every key once
        totalComparisons += static_cast<double>(length) * static_cast<double>(length + 1) / 2.0;
    }

    if (stats.usedBuckets > 0) {
        stats.avgChainUsed = static_cast<double>(t.count) / static_cast<double>(stats.usedBuckets);
    }
    if (t.count > 0) {
        stats.avgProbesHit = totalComparisons / static_cast<double>(t.count);
    }

    return stats;
}
