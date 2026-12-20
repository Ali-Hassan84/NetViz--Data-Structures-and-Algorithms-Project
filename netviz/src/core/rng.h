// rng.h - deterministic pseudo-random number generator (xorshift64*).
// Same seed => same sequence on every platform, which keeps synthetic
// graphs and the benchmark data reproducible.
#pragma once

#include <cstdint>

struct Rng {
    uint64_t state;
};

// Seed the generator. splitmix64 is used first so that small seeds
// (1, 2, 3, ...) still produce unrelated starting states.
inline void RngSeed(Rng& r, uint64_t seed) {
    uint64_t z = seed + 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    z ^= (z >> 31);
    r.state = (z != 0) ? z : 0x9E3779B97F4A7C15ULL;
}

// Return the next 64-bit random number and advance the state.
// The exact bit operations and constant below must not change, otherwise
// fixed-seed graphs and tests would produce different numbers.
inline uint64_t RngNext(Rng& r) {
    uint64_t x = r.state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    r.state = x;
    return x * 2685821657736338717ULL;
}

// Uniform random number in [0, 1) as a double.
inline double RngDouble(Rng& r) {
    return static_cast<double>(RngNext(r) >> 11) * (1.0 / 9007199254740992.0);
}

// Uniform random integer in [0, n). Returns 0 when n is 0.
inline uint32_t RngInt(Rng& r, uint32_t n) {
    if (n == 0) return 0;
    return static_cast<uint32_t>((RngNext(r) >> 32) % n);
}
