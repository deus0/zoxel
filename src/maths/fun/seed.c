static inline uint seed_rand(uint seed) {
    seed ^= seed >> 16;
    seed *= 0x7feb352d;
    seed ^= seed >> 15;
    seed *= 0x846ca68b;
    seed ^= seed >> 16;
    return seed;
}

// NOTE: Max is Exclusive (node including max)
static inline int seed_range(uint seed, int min, int max) {
#ifdef zox_safety_checks
    if (min >= max) {
        zox_loge("Invalid seed range [%i:%i]", min, max);
        return 0;
    }
#endif
    return min + (seed_rand(seed) % (max - min));
}

static inline uint position_seed(uint base_seed, int3 position) {
    uint seed = base_seed;
    seed ^= (uint) position.x * 0x9E3779B1u;
    seed ^= (uint) position.y * 0x85EBCA77u;
    seed ^= (uint) position.z * 0xC2B2AE3Du;
    return seed_rand(seed);
}

static inline uint position_seed2(uint base_seed, int2 position) {
    uint seed = base_seed ^ 0x4B1D5A37u; // 2D domain tag
    seed ^= (uint)position.x * 0x9E3779B1u;
    seed ^= (uint)position.y * 0x85EBCA77u;
    return seed_rand(seed);
}

// a seeded value from min to max (min itself when they're the same: a fixed size)
static inline float seed_rangef(uint seed, float min, float max) {
#ifdef zox_safety_checks
    if (min > max) {
        zox_loge("Invalid seed range [%f:%f]", min, max);
        return min;
    }
#endif
    float t = (float) seed_rand(seed) / (float) UINT_MAX;
    return min + t * (max - min);
}

// Seeded streams: a generator that draws many values from one seed (a dungeon's rooms) keeps a uint state and draws
//  the next value from it, so the same seed always draws the same sequence, whatever else runs (zox_rand is shared,
//  its draws depend on who drew before)
//  - seed_stream: a stream's first state from a seed and a salt (each use of one seed its own salt)
//  - seed_next: the next value, seed_next_range from min to max (exclusive, as seed_range), seed_next_chance a
//    percent, seed_next_shuffle a seeded order of bytes
//  - tst maths_seed_stream
static inline uint seed_stream(uint seed, uint salt) {
    return seed_rand(seed ^ seed_rand(salt + 0x6A09E667u));
}

static inline uint seed_next(uint* state) {
    *state += 0x9E3779B9u;  // a weyl step: no state repeats before 2^32 draws, even from a zero seed
    return seed_rand(*state);
}

// min to max, max exclusive; min when the range is empty
static inline int seed_next_range(uint* state, int min, int max) {
    const uint value = seed_next(state);
    return max > min ? min + (int) (value % (uint) (max - min)) : min;
}

// 1 percent of the time out of 100
static inline byte seed_next_chance(uint* state, byte percent) {
    return seed_next(state) % 100 < percent;
}

// a seeded order of count bytes (Fisher Yates)
static inline void seed_next_shuffle(uint* state, byte* values, int count) {
    for (int i = count - 1; i > 0; i--) {
        const int j = seed_next_range(state, 0, i + 1);
        const byte swap = values[i];
        values[i] = values[j];
        values[j] = swap;
    }
}

// A generator's own seed from its realm's and its key (doc/engine/seeds.md): seed_of(realm seed, "ore", 2)
//  - the same realm seed, key and index give the same seed, whatever ran before it: a generator added, removed or
//    moved changes no other's (an offset added on each draw did: a block added first changed every later one)
//  - the key's a role ("dirt", "ore", "chest"), never a display name; the index its nth of that role
//  - 0 to 2^31: it fits where seeds are cast (uint, int), modulo stays positive
//  - its values never change (tst maths_seed_of pins them): a change reseeds every realm
static inline lint seed_of(lint seed, const char* key, uint index) {
    ulong hash = 0xCBF29CE484222325ull;     // fnv-1a over its key
    for (const char* c = key; c && *c; c++) {
        hash = (hash ^ (byte) *c) * 0x100000001B3ull;
    }
    ulong z = (ulong) seed ^ hash ^ ((ulong) index * 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;    // splitmix64's finish: every bit mixed
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return (lint) (z & 0x7FFFFFFFull);
}
