// What a column's continent makes of its height, added to its biome's noise: the sea's floor, coasts, plains, high land
//  - a continent's cell is a region: a column's is blended from the 4 round it, so the land rises over hundreds of blocks
typedef struct {
    int2 first;         // the region its lowest corner is
    byte lands[4];
    byte made;
} TerrainLand;          // the 4 cells last read, a tunk's columns are all between the same

// blocks up or down by a LandMap's height, at terrain_world_scale 1. The noise is about 23 high, 3 over the sea
static const byte terrain_lift_lands[] = { 0, 64, 86, 104, 130, 170, 255 };
static const float terrain_lift_blocks[] = { -18, -14, -7, 2, 4, 11, 21 };
#define terrain_land_open_sea 88    // under this no ground comes near the surface: no roads or towns

static inline float terrain_land_lift(float land) {
    byte i = 1;
    while (i < sizeof(terrain_lift_lands) - 1 && land > terrain_lift_lands[i]) {
        i++;
    }
    const float t = (land - terrain_lift_lands[i - 1]) / (terrain_lift_lands[i] - terrain_lift_lands[i - 1]);
    return float_lerp(terrain_lift_blocks[i - 1], terrain_lift_blocks[i], t) * terrain_world_scale();
}

static inline float terrain_land_at(ecs* world, entity terrain, lint seed, TerrainLand* cells, int region_blocks, int2 column) {
    // a cell's height is its middle's
    const int2 at = { column.x - region_blocks / 2, column.y - region_blocks / 2 };
    const int2 first = { floor_div(at.x, region_blocks), floor_div(at.y, region_blocks) };
    if (!cells->made || !int2_equals(cells->first, first)) {
        for (byte i = 0; i < 4; i++) {
            cells->lands[i] = continent_land_read(world, terrain, seed, (int2) { first.x + (i & 1), first.y + (i >> 1) });
        }
        cells->first = first;
        cells->made = 1;
    }
    const float x = (at.x - first.x * region_blocks) / (float) region_blocks;
    const float y = (at.y - first.y * region_blocks) / (float) region_blocks;
    return float_lerp(float_lerp(cells->lands[0], cells->lands[1], x), float_lerp(cells->lands[2], cells->lands[3], x), y);
}
