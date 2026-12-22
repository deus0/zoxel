// A column's climate, temperature and moisture about 0 to 1: its continent's (continents/fun/climate.c), blended from the 4
//  regions' cells round it, and a small noise of its own, so where two biomes meet is ragged and not a smooth line
#define zox_biome_climate_frequency 0.06
#define zox_biome_climate_octaves 3
#define zox_biome_climate_rough 0.4f    // the noise's share, half of it either way

// a climate as it is worked with, 0 to 1 each, and as data holds it: degrees and percent
#define climate_coldest -20.0f
#define climate_hottest 45.0f
static inline float2 climate_real(float2 c) {
    return (float2) { climate_coldest + c.x * (climate_hottest - climate_coldest), c.y * 100 };
}

static inline float2 climate_unit(float2 c) {
    return (float2) { (c.x - climate_coldest) / (climate_hottest - climate_coldest), c.y / 100 };
}

typedef struct {
    ecs* world;
    entity terrain;     // 0 none: planned from the seed alone
    lint seed;
    byte terrain_length;
    int2 first;         // the region the lowest cell read is
    byte2 cells[4];     // the 4 last read, a tunk's columns are all between the same
    byte made;
} TerrainClimate;

static inline TerrainClimate terrain_climate_begin(ecs* world, entity terrain, lint seed, byte terrain_length) {
    return (TerrainClimate) { .world = world, .terrain = terrain, .seed = seed, .terrain_length = terrain_length };
}

static inline float2 get_biome_climate(TerrainClimate* c, int2 column) {
    float2 across;
    const int2 first = continent_corner(column, region_dividor * c->terrain_length, &across);
    if (!c->made || !int2_equals(c->first, first)) {
        for (byte i = 0; i < 4; i++) {
            c->cells[i] = continent_climate_read(c->world, c->terrain, c->seed, (int2) { first.x + (i & 1), first.y + (i >> 1) });
        }
        c->first = first;
        c->made = 1;
    }
    const byte2* cells = c->cells;
    const float spread = c->terrain_length * terrain_world_scale();
    const double x = noise_positiver2 + (column.x / spread);
    const double y = noise_positiver2 + (column.y / spread);
    return (float2) {
        continent_blend(cells[0].x, cells[1].x, cells[2].x, cells[3].x, across) / 255 + zox_biome_climate_rough *
            ((float) perlin_octaves(x, y, zox_biome_climate_frequency, c->seed, zox_biome_climate_octaves) - 0.5f),
        continent_blend(cells[0].y, cells[1].y, cells[2].y, cells[3].y, across) / 255 + zox_biome_climate_rough *
            ((float) perlin_octaves(x, y, zox_biome_climate_frequency, c->seed + 7919, zox_biome_climate_octaves) - 0.5f)
    };
}
