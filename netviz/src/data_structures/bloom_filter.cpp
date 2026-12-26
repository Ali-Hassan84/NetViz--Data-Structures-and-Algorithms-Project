#include "bloom_filter.h"
#include "hash_functions.h"

void BloomFree(BloomFilter& filter) {
    delete[] filter.bits;
    filter = {};
}

void BloomInit(BloomFilter& filter, size_t count) {
    BloomFree(filter);
    size_t words = (count * 12 + 63) / 64;
    filter.bitCount = words * 64;
    filter.bits = new uint64_t[words]();
}

// derive seven positions from the id and an odd stride
template <typename Visit> static bool Probe(const BloomFilter& filter, const std::string& key, Visit visit) {
    if (!filter.bitCount) return false;
    uint64_t hash = HashFnv1a(key);
    uint64_t step = (hash >> 32) | 1;
    for (int i = 0; i < 7; ++i, hash += step) {
        size_t pos = hash % filter.bitCount;
        if (!visit(pos / 64, uint64_t(1) << (pos % 64))) return false;
    }
    return true;
}

void BloomAdd(BloomFilter& filter, const std::string& key) {
    Probe(filter, key, [&](size_t word, uint64_t mask) {
        filter.bits[word] |= mask;
        return true;
    });
}

bool BloomMayContain(const BloomFilter& filter, const std::string& key) {
    return Probe(filter, key, [&](size_t word, uint64_t mask) { return (filter.bits[word] & mask) != 0; });
}
