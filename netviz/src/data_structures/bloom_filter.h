#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

struct BloomFilter {
    uint64_t* bits = nullptr;
    size_t bitCount = 0;
};

void BloomInit(BloomFilter& filter, size_t count);
void BloomAdd(BloomFilter& filter, const std::string& key);
bool BloomMayContain(const BloomFilter& filter, const std::string& key);
void BloomFree(BloomFilter& filter);
