// A tunk's map (BiomeMap, HeightMap, VegetationMap, TownMap): a value a column at its lod, a cell's its corner's column
//  - from_array: made whole from a grid (x + y * cells a side); a system draws in a grid of its own, then this
//  - getv: a column's value at any depth, coarser than it's made its cell's corner, 0 if there's no map
//  - to_array: its grid back, to draw over; made: it's there at a depth
static inline byte tunk_map_value(const byte* values, int length, byte depth, byte2 position) {
    if (!length) {
        return 0;
    }
    const byte made = __builtin_ctz(length) / 2;
    const int x = depth > made ? position.x >> (depth - made) : position.x << (made - depth);
    const int y = depth > made ? position.y >> (depth - made) : position.y << (made - depth);
    return values[x + (y << made)];
}

#define zoxc_tunk_map(T)\
zoxc_arrayd(T, byte);\
static inline byte made_##T(const T* map, byte depth) { return map->length == 1 << (depth * 2); }\
static inline byte getv_##T(const T* map, byte depth, byte2 position) { return tunk_map_value(map->value, map->length, depth, position); }\
static inline void from_array_##T(T* map, byte depth, const byte* values) {\
    resize_##T(map, 1 << (depth * 2));\
    memcpy(map->value, values, map->length);\
}\
static inline void to_array_##T(const T* map, byte depth, byte* values) {\
    for (int i = 0; i < 1 << (depth * 2); i++) {\
        values[i] = getv_##T(map, depth, (byte2) { i & ((1 << depth) - 1), i >> depth });\
    }\
}
