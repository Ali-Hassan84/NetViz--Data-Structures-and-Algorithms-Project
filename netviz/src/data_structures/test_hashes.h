#pragma once
#include "hash_functions.h"

// constant hashes force every id into the same chain for testing
inline uint64_t HashWeakConstant(const std::string&) {
    return 42;
}

inline uint64_t HashWeakFirstChar(const std::string& key) {
    if (key.empty()) return 0;
    return static_cast<unsigned char>(key[0]);
}

inline uint64_t HashWeakLength(const std::string& key) {
    return key.size();
}
