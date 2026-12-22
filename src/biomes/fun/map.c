// A square of columns' biomes, drawn by area (biome_map_system): if its 4 corners' climates are the same biome's, with
//  room for how far the noise can bend between them, all of it is, else its 4 quarters are asked, down to a column
//  - a biome's climates are a convex shape (nearest center), so any mix of the corners' is inside it too
//  - so the same as every column on its own (get_biome_index), tst biome_map

// the most a climate is off its corners' mix in a square this many blocks a side: a curve bends off its chord by its
//  width squared / 8 for each unit of its second slope, both ways across it
//  - only the climate's own noise bends: the blend of its continent's cells is the corners' mix, a square is never over two
//  - a perlin noise's second slope is 9 at most a lattice cell (its fades' 6 over values 2 apart and twice their slope
//    1.5 over gradients 2 apart, halved into 0 to 1), an octave has twice the last's and the first half of one
static inline float biome_climate_bend(float blocks, byte terrain_length) {
    const float cells = blocks * zox_biome_climate_frequency / (terrain_length * terrain_world_scale());
    const float slope2 = 9 * 0.5f * ((1 << zox_biome_climate_octaves) - 1);
    return zox_biome_climate_rough * sqrtf(2) * cells * cells / 8 * slope2 * 2 + 0.00001f;
}

typedef struct {
    const BiomeClimates* climates;
    TerrainClimate* climate;
    int2 start;     // its first column, in blocks
    int step;       // blocks between columns
    int side;       // columns a side
    byte* values;   // x + y * side
    byte lod;
    const BiomeMap* old;    // coarser, its columns kept; NULL none
    int samples;    // climates worked out
} BiomeGrid;

static void draw_biome_square(BiomeGrid* g, int2 corner, int size) {
    const float bend = biome_climate_bend((size - 1) * g->step, g->climate->terrain_length);
    byte biome = 0, one = 1;
    for (byte i = 0; i < (size == 1 ? 1 : 4) && one; i++) {
        const int2 column = { corner.x + (i & 1) * (size - 1), corner.y + (i >> 1) * (size - 1) };
        const byte2 cell = { column.x, column.y };
        if (size <= 2 && g->old && has_BiomeMap(g->old, g->lod, cell)) {
            g->values[column.x + column.y * g->side] = getv_BiomeMap(g->old, g->lod, cell);
            continue;
        }
        const float2 climate = get_biome_climate(g->climate,
            (int2) { g->start.x + column.x * g->step, g->start.y + column.y * g->step });
        const byte at = get_biome_index_at(g->climates, climate);
        g->samples++;
        biome = i ? biome : at;
        one = at == biome;
        // how near the line between it and each other biome
        const float2 center = g->climates->centers[at];
        const float nearest = biome_climate_distance(climate, center);
        for (byte b = 0; b < g->climates->count && one && size > 2; b++) {
            const float distance = biome_climate_distance(climate, g->climates->centers[b]);
            one = distance * distance - nearest * nearest >= 2 * bend * biome_climate_distance(center, g->climates->centers[b]);
        }
        if (size <= 2) {
            g->values[column.x + column.y * g->side] = at;
            one = 1;
        }
    }
    if (size <= 2) {
        return;
    }
    if (one) {
        for (int y = 0; y < size; y++) {
            memset(g->values + corner.x + (corner.y + y) * g->side, biome, size);
        }
        return;
    }
    const int half = size / 2;
    for (byte i = 0; i < 4; i++) {
        draw_biome_square(g, (int2) { corner.x + (i & 1) * half, corner.y + (i >> 1) * half }, half);
    }
}
