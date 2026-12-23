// The regions far round a stream point as maps, no tunks (--maps-regions <n>: n regions each way, 8 is 17 x 17, 8704
//  blocks a side, about a cube world's face)
//  - loaded by region_far alone (terrains/voxel/sys/area_stream.c), then drawn a pixel every maps_regions_scale
//    blocks, the land worked out at each: what tunks at full detail would have there
//  - regions_height, regions_biome, regions_lod (each region's SimulationLod, white in full, darker coarser),
//    regions_temperature and regions_humidity (what each region holds, coarser by its lod),
//    regions_mountain (what mountains add to the land, brighter the more),
//    regions_plan (towns violet, mountains white, dungeons pink, roads orange, over the heights; caves, nodes and the
//    roads left out are only in the tables)
//  - regions.tsv: a row a region, what was placed in it
#define maps_regions_scale 8
int maps_regions = 0;

// 1 once every region is there, generated, its towns too
static inline byte maps_regions_ready(ecs* world, entity terrain, int* done, int* total) {
    const RegionLinks* regions = zox_get(terrain, RegionLinks);
    *done = *total = 0;
    for (int y = -maps_regions; y <= maps_regions; y++)
    for (int x = -maps_regions; x <= maps_regions; x++) {
        const entity region = int2_hashmap_get(regions->value, (int2) { x, y });
        (*total)++;
        *done += zox_valid(region) && maps_dump_region_done(world, region) && !zox_has(region, GenerateClimate);
    }
    return *done == *total && !zox_get(terrain, TerrainSpawnQueue)->count;
}

// a region's land, its mountains on it, and its lod
static void maps_regions_land(MapsPlan* p, entity region, int2 at, const BiomeClimates* climates, byte* biomes, byte* lods,
    byte* temperatures, byte* humidities, byte* raised)
{
    ecs* world = p->world;
    const int blocks = maps_dump_region_blocks(world, p->terrain);
    MountainShape mountains[zox_children_capacity];
    int count = 0;
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Mountain) && count < zox_children_capacity) {
                mountains[count++] = mountain_shape_of(world, it.entities[i]);
            }
        }
    }
    const byte lod = zox_getv(region, SimulationLod);
    const byte shade = lod == region_lod_none ? 0 : (byte) (255 >> int_min(lod, 7));
    const byte depth = region_climate_lod_depth(lod);
    const int cell = blocks / octree_size(depth);
    const TemperatureMap* temperature = zox_get(region, TemperatureMap);
    const HumidityMap* humidity = zox_get(region, HumidityMap);
    for (int z = 0; z < blocks; z += p->scale)
    for (int x = 0; x < blocks; x += p->scale) {
        const int2 block = { at.x * blocks + x, at.y * blocks + z };
        const int px = (block.x - p->low.x) / p->scale, py = (block.y - p->low.y) / p->scale;
        const int bare = terrain_height_at(&p->heights, block);
        int ground = bare;
        for (int i = 0; i < count; i++) {
            ground = mountain_ground_at(&mountains[i], block, ground, p->top);
        }
        const byte r = (byte) int_min(255, (ground - bare) * 8);
        maps_dump_set(raised, p->side, px, py, bare < p->sea && !r ? (color) { 10, 20, 60, 255 } : (color) { 30 + r * 7 / 8, 40 + r * 5 / 6, 30 + r / 2, 255 });
        maps_dump_set(p->image, p->side, px, py, maps_dump_height_color(ground, p->sea, p->top));
        maps_dump_set(biomes, p->side, px, py, maps_dump_biome_color(get_biome_index(&p->heights.climate, block, climates)));
        const byte2 at_cell = { x / cell, z / cell };
        maps_dump_set(temperatures, p->side, px, py, maps_dump_climate_color(getv_TemperatureMap(temperature, depth, at_cell), 0));
        maps_dump_set(humidities, p->side, px, py, maps_dump_climate_color(getv_HumidityMap(humidity, depth, at_cell), 1));
        // its border darker, so equal lods still show their regions
        const byte s = x && z ? shade : shade / 2;
        maps_dump_set(lods, p->side, px, py, (color) { s, s, s, 255 });
    }
}

static void maps_regions_row(MapsPlan* p, entity region, int2 at, FILE* table) {
    ecs* world = p->world;
    int towns = 0, mountains = 0, caves = 0, others = 0;
    iter it = zox_children(world, region);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Town)) {
                towns++;
            } else if (zox_has(e, Mountain)) {
                mountains++;
            } else if (zox_has(e, CaveSegments)) {
                caves++;
            } else {
                others++;
            }
        }
    }
    fprintf(table, "%i\t%i\t%i\t%i\t%i\t%i\t%i\t%i\t%i\n", at.x, at.y, zox_getv(region, SimulationLod), towns, mountains, caves, others,
        zox_has(region, RegionSettled) ? zox_getv(region, RegionSettled) : 0, zox_has(region, RegionDanger) ? zox_getv(region, RegionDanger) : 0);
}

void maps_regions_write(ecs* world, entity terrain) {
    const int blocks = maps_dump_region_blocks(world, terrain);
    const int side = blocks * (maps_regions * 2 + 1) / maps_regions_scale;
    const size_t size = (size_t) side * side * 3;
    byte* heights = calloc(size, 1);
    byte* biomes = calloc(size, 1);
    byte* lods = calloc(size, 1);
    byte* temperatures = calloc(size, 1);
    byte* humidities = calloc(size, 1);
    byte* raised = calloc(size, 1);
    MapsPlan p = { .world = world, .terrain = terrain, .image = heights, .side = side, .low = int2_single(-blocks * maps_regions),
        .scale = maps_regions_scale, .sea = terrain_sea_height * render_distance_y,
        .top = render_distance_y * octree_size(zox_getv(terrain, NodeDepth)) - 1 };
    zox_mkdirs(maps_dump_out);
    maps_legend_write(world, terrain, p.scale, p.low.x, p.top);
    FILE* table = maps_plan_table("regions", "region_x\tregion_z\tlod\ttowns\tmountains\tcaves\tothers\tsettled\tdanger");
    FILE* zones = maps_plan_table("zones", maps_plan_zones_columns);
    FILE* caves = maps_plan_table("caves", maps_plan_caves_columns);
    FILE* nodes = maps_plan_table("nodes", maps_plan_nodes_columns);
    p.roads = maps_plan_table("highways", maps_plan_roads_columns);
    p.along = maps_plan_table("along", maps_plan_along_columns);
    const entity realm = zox_get_parent(world, terrain);
    const BiomeClimates climates = get_biome_climates(world, zox_get(realm, BiomeLinks));
    if (table && zones && caves && nodes && p.roads && p.along && terrain_heights_begin(world, terrain, &p.heights)) {
        const RegionLinks* regions = zox_get(terrain, RegionLinks);
        for (byte pass = 0; pass < 3; pass++) {
            for (int y = -maps_regions; y <= maps_regions; y++)
            for (int x = -maps_regions; x <= maps_regions; x++) {
                const int2 at = { x, y };
                const entity region = int2_hashmap_get(regions->value, at);
                if (!zox_valid(region)) {
                    continue;
                }
                if (pass == 0) {
                    maps_regions_land(&p, region, at, &climates, biomes, lods, temperatures, humidities, raised);
                    maps_regions_row(&p, region, at, table);
                } else if (pass == 1) {
                    maps_plan_zones(&p, region, at, zones, caves);
                } else {
                    maps_plan_highways(&p, at, nodes);
                }
            }
            if (pass == 0) {
                maps_dump_save("regions_height", heights, side);
                maps_dump_save("regions_biome", biomes, side);
                maps_dump_save("regions_lod", lods, side);
                maps_dump_save("regions_mountain", raised, side);
                maps_dump_save("regions_temperature", temperatures, side);
                maps_dump_save("regions_humidity", humidities, side);
            }
        }
        maps_dump_save("regions_plan", heights, side);
    }
    FILE* files[] = { table, zones, caves, nodes, p.roads, p.along };
    for (byte i = 0; i < 6; i++) {
        if (files[i]) {
            fclose(files[i]);
        }
    }
    free(heights);
    free(biomes);
    free(lods);
    free(temperatures);
    free(raised);
    free(humidities);
    zox_log("[maps] [%i x %i] regions, [%i] blocks a side, [%i] roads, seed [%li], in [%s]", maps_regions * 2 + 1,
        maps_regions * 2 + 1, blocks * (maps_regions * 2 + 1), p.road, (long) maps_dump_seed, maps_dump_out);
}
