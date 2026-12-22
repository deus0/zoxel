// Biomes and the height of the terrain, as functions of a column's position (biome_map_system,
//  height_map_system, tst biome_heights and biome_map)
//  - climate (fun/climate.c): temperature and moisture put each column at a point in climate space
//  - each realm biome likes one climate, its center there (BiomeClimate), a column's biome is the nearest center (any
//    biomes can meet, not a line where biome 3 only ever touches 2 and 4)
//  - heights blend: each biome near a column weighs by how much farther its center is than the nearest,
//    where two meet they weigh the same, so heights have no step there (they had raises, tst biome_heights)
#define zox_terrain_octaves 8
#define zox_terrain_height_multiplier 3
#define zox_biomes_max 32
float zox_biome_blend = 0.035f;     // climate distance a blend fades over, 0 for hard edges

typedef struct {
    float2 centers[zox_biomes_max];
    byte count;
} BiomeClimates;

static inline float biome_climate_distance(float2 a, float2 b) {
    const float dx = a.x - b.x, dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// the climates a realm's biomes like (BiomeClimate)
static inline BiomeClimates get_biome_climates(ecs* world, const BiomeLinks* biomes) {
    BiomeClimates climates = { .count = (byte) int_min(biomes->length, zox_biomes_max) };
    for (byte b = 0; b < climates.count; b++) {
        const entity biome = biomes->value[b];
        climates.centers[b] = zox_valid(biome) ? climate_unit(zox_getv(biome, BiomeClimate)) : float2_half;
    }
    return climates;
}

// a climate's biome: the nearest center
static inline byte get_biome_index_at(const BiomeClimates* climates, float2 climate) {
    byte nearest = 0;
    float nearest_distance = 10;
    for (byte b = 0; b < climates->count; b++) {
        const float d = biome_climate_distance(climate, climates->centers[b]);
        if (d < nearest_distance) {
            nearest_distance = d;
            nearest = b;
        }
    }
    return nearest;
}

static inline byte get_biome_index(TerrainClimate* climate, int2 global_position, const BiomeClimates* climates) {
    return get_biome_index_at(climates, get_biome_climate(climate, global_position));
}

// one biome's height at a column, unclamped
static inline float get_biome_height(int2 global_position, byte terrain_length, lint seed, float frequency) {
    const float scale = terrain_world_scale();
    const double perlin_x = noise_positiver2 + (global_position.x / (terrain_length * scale));
    const double perlin_y = noise_positiver2 + (global_position.y / (terrain_length * scale));
    const double perlin_value = perlin_octaves(perlin_x, perlin_y, frequency, seed, zox_terrain_octaves);
    return (float) (perlin_value * terrain_length * zox_terrain_height_multiplier * scale);
}

// the terrain's height at a column, the biomes near it blended by their weights (blend 0: the nearest only)
//  - frequencies: each biome's BiomeHeightFrequency
//  - lift: blocks up or down its place adds to that (heights/fun/land.c)
static inline int get_terrain_height(
    TerrainClimate* climate_at,
    int2 global_position,
    const float* frequencies,
    const BiomeClimates* climates,
    int max_height,
    float blend,
    float lift)
{
    const byte terrain_length = climate_at->terrain_length;
    const lint seed = climate_at->seed;
    float height = 0;
    if (climates->count == 1) {
        height = get_biome_height(global_position, terrain_length, seed, frequencies[0]);
    } else if (climates->count) {
        const float2 climate = get_biome_climate(climate_at, global_position);
        float distances[zox_biomes_max];
        float nearest = 10;
        byte nearest_biome = 0;
        for (byte b = 0; b < climates->count; b++) {
            distances[b] = biome_climate_distance(climate, climates->centers[b]);
            if (distances[b] < nearest) {
                nearest = distances[b];
                nearest_biome = b;
            }
        }
        if (blend <= 0) {
            height = get_biome_height(global_position, terrain_length, seed, frequencies[nearest_biome]);
        } else {
            // weights fade to 0 at 4 blends farther than the nearest, so only biomes close by cost a height
            const float cutoff = expf(-4.0f);
            float weights = 0;
            for (byte b = 0; b < climates->count; b++) {
                const float weight = expf(-(distances[b] - nearest) / blend) - cutoff;
                if (weight <= 0) {
                    continue;
                }
                height += weight * get_biome_height(global_position, terrain_length, seed, frequencies[b]);
                weights += weight;
            }
            height /= weights;
        }
    }
    const int value = (int) floorf(height + lift);
    return value < 0 ? 0 : (value > max_height ? max_height : value);
}
