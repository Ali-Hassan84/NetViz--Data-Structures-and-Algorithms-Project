#include "hash_table.h"
#include <cstdio>
#include <cstdlib>

// -----------------------------------------------------------------------------
// Hash functions
// -----------------------------------------------------------------------------

// FNV-1a: start with a fixed number, then mix every character into the hash.
uint64_t HashFnv1a(const std::string& key) {
    uint64_t hash = 14695981039346656037ULL;       // FNV offset basis
    for (size_t i = 0; i < key.size(); ++i) {
        hash ^= static_cast<unsigned char>(key[i]);
        hash *= 1099511628211ULL;                  // FNV prime
    }
    return hash;
}

// The next three hashes are deliberately weak. Tests use them to create long
// chains and prove that the hash table still works correctly.

uint64_t HashWeakConstant(const std::string&) {
    return 42;                                     // every key gets the same bucket
}

uint64_t HashWeakFirstChar(const std::string& key) {
    if (key.empty()) return 0;
    return static_cast<unsigned char>(key[0]);
}

uint64_t HashWeakLength(const std::string& key) {
    return key.size();
}

// -----------------------------------------------------------------------------
// Small helpers
// -----------------------------------------------------------------------------

// Convert a 64-bit hash into a bucket number from 0 to capacity - 1.
// Capacity is a power of two, so "& (capacity - 1)" works like "% capacity".
// FNV puts most of its variety in the high bits, so we XOR the high 32 bits
// into the low 32 bits before choosing a bucket.
static size_t HashToBucket(uint64_t hash, size_t capacity) {
    uint64_t highBits = hash >> 32;
    uint64_t mixed = hash ^ highBits;
    return static_cast<size_t>(mixed & (capacity - 1));
}

// Smallest power of two that is at least n (and at least 8).
static size_t RoundUpToPowerOfTwo(size_t n) {
    size_t capacity = 8;
    while (capacity < n) capacity = capacity * 2;
    return capacity;
}

// A bucket array is just an array of pointers to HashEntry. Each pointer is
// either nullptr (empty bucket) or the head of a singly linked list.
static HashEntry** AllocateBuckets(size_t capacity) {
    HashEntry** buckets = static_cast<HashEntry**>(
        std::calloc(capacity, sizeof(HashEntry*)));
    if (!buckets) {
        std::fprintf(stderr, "fatal: out of memory\n");
        std::abort();
    }
    return buckets;
}

// Number of entries stored in one bucket's chain.
static size_t ChainLength(const HashEntry* first) {
    size_t length = 0;
    for (const HashEntry* entry = first; entry != nullptr; entry = entry->next) {
        ++length;
    }
    return length;
}

// -----------------------------------------------------------------------------
// Public operations
// -----------------------------------------------------------------------------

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

// Create a new, larger bucket array and move every existing entry into it.
// The HashEntry objects themselves are reused; no new entries are allocated.
void HashTableResize(HashTable& t, size_t newCapacity) {
    newCapacity = RoundUpToPowerOfTwo(newCapacity);
    if (newCapacity == t.capacity) return;

    HashEntry** newBuckets = AllocateBuckets(newCapacity);

    for (size_t oldBucket = 0; oldBucket < t.capacity; ++oldBucket) {
        HashEntry* entry = t.buckets[oldBucket];
        while (entry != nullptr) {
            // Save "next" before changing entry->next below.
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

    // Duplicate IDs are not allowed. The cached hash is a quick first check;
    // the full string comparison is only needed when the hashes match.
    for (HashEntry* entry = t.buckets[bucket]; entry != nullptr; entry = entry->next) {
        if (entry->hash == hash && entry->node->id == node->id) {
            return false;
        }
    }

    // Insert the new entry at the front of the bucket's linked list.
    HashEntry* newEntry = new HashEntry();
    newEntry->node = node;
    newEntry->hash = hash;
    newEntry->next = t.buckets[bucket];
    t.buckets[bucket] = newEntry;
    t.count++;

    // Keep the load factor at or below 0.75: count / capacity > 3 / 4.
    // Multiplying avoids floating-point division and rounding.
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
            // Remove current from the chain. If there is no previous entry,
            // current is the first entry, so update the bucket itself.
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

    // A chain of length L takes 1 + 2 + ... + L = L * (L + 1) / 2
    // comparisons if every key in it is looked up once.
    double totalComparisons = 0.0;

    for (size_t i = 0; i < t.capacity; ++i) {
        size_t length = ChainLength(t.buckets[i]);

        if (length == 0) stats.emptyBuckets++;
        else             stats.usedBuckets++;

        if (length > stats.maxChain) stats.maxChain = length;

        // Chain lengths 0..6 get their own slot; 7 or more share slot 7.
        if (length < 7) stats.histogram[length]++;
        else            stats.histogram[7]++;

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
