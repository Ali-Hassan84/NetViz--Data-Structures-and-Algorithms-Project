#include "hash_functions.h"

uint64_t HashFnv1a(const std::string& key) {
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < key.size(); ++i) {
        hash ^= static_cast<unsigned char>(key[i]);
        hash *= 1099511628211ULL;
    }
    return hash;
}
