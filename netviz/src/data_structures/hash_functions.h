#pragma once
#include <cstdint>
#include <string>

typedef uint64_t (*HashFn)(const std::string& key);

uint64_t HashFnv1a(const std::string& key);
