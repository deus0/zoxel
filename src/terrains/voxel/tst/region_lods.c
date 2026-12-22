// tst: region_lods, regions simulated coarser the further their closest streamer is (sys/area_stream.c)
//  - world_only's terrain, a streamer in region 0, 0: every region the stream spawned is at 0 (its own, those next to it)
//  - it goes 4 regions along x (region_far 3 keeps them), then the regions by it are at 0, those 2 and 3 away at 1, 4 and 5 away at 2
//  - each one's climate maps (biomes/sys/climate_maps.c) are at its lod's detail, each cell the land's own climate there
//  - run: bash bsh/tst.sh region_lods
#define zox_tst_region_lods_moved 4
static byte zox_tst_region_lods_stage = 0;
static entity zox_tst_region_lods_streamer = 0;
static int zox_tst_region_lods_first = 0, zox_tst_region_lods_first_off = 0;

// a region's climate maps against the climate worked out at each cell, how many differ (-1: not at its lod's detail)
static int zox_tst_region_climate_off(ecs* world, entity terrain, entity region) {
    const byte depth = region_climate_lod_depth(zox_getv(region, SimulationLod));
    const TemperatureMap* temperature = zox_get(region, TemperatureMap);
    const HumidityMap* humidity = zox_get(region, HumidityMap);
    if (!made_TemperatureMap(temperature, depth) || !made_HumidityMap(humidity, depth)) {
        return -1;
    }
    const int2 start = zox_getv(region, BlockPosition2);
    const int length = octree_size(depth), cell = zox_getv(region, BlockSize2).x / length;
    TerrainClimate climate_at = terrain_climate_begin(world, terrain, zox_getv(terrain, Seed), octree_size(zox_getv(terrain, NodeDepth)));
    int off = 0;
    for (int y = 0; y < length; y++) for (int x = 0; x < length; x++) {
        const float2 climate = get_biome_climate(&climate_at, (int2) { start.x + x * cell, start.y + y * cell });
        const byte2 at = { x, y };
        off += getv_TemperatureMap(temperature, depth, at) != (byte) (clampf(climate.x, 0, 1) * 255) ||
            getv_HumidityMap(humidity, depth, at) != (byte) (clampf(climate.y, 0, 1) * 255);
    }
    return off;
}

static int zox_tst_region_lod(ecs* world, entity terrain, int x) {
    const entity region = int2_hashmap_get(zox_get(terrain, RegionLinks)->value, (int2) { x, 0 });
    return zox_valid(region) ? zox_getv(region, SimulationLod) : -1;
}

byte zox_tst_region_lods_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float region = region_dividor * octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    if (!zox_tst_region_lods_streamer) {
        zox_tst_region_lods_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { region / 2, 0, region / 2 });
        zox_setv(zox_tst_region_lods_streamer, StreamerLevel, stream_level_tunk);
        return 0;
    }
    const RegionLinks* regions = zox_get(terrain, RegionLinks);
    zox_tst_progress(zox_get(terrain, TerrainSpawnQueue)->count + zox_tst_region_lods_stage * 100000);
    zox_tst_waiting = "the streamer's regions and their lods";
    const int here = zox_tst_region_lods_stage * zox_tst_region_lods_moved;
    if (!zox_valid(int2_hashmap_get(regions->value, (int2) { here + 1, 0 })) ||
        zox_count_ids(zox_id(GenerateClimate)) ||
        !zox_tst_streamer_caught_up(world, terrain, zox_tst_region_lods_streamer)) {
        return 0;
    }
    if (zox_tst_region_lods_stage) {
        return 1;
    }
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
        const entity e = int2_hashmap_get(regions->value, (int2) { x, y });
        zox_tst_region_lods_first += zox_valid(e);
        zox_tst_region_lods_first_off += zox_valid(e) && zox_getv(e, SimulationLod) != 0;
    }
    region_far = 3;     // keeps the ones left behind, too far for its tunks
    zox_setv(zox_tst_region_lods_streamer, Position3D, ((float3) { region * (zox_tst_region_lods_moved + 0.5f), 0, region / 2 }));
    zox_tst_region_lods_stage = 1;
    return 0;
}

void zox_tst_region_lods_check(ecs* world) {
    region_far = 0;
    const entity terrain = zox_tst_world_terrain;
    zox_tst_check(zox_tst_region_lods_first == 9 && !zox_tst_region_lods_first_off,
        "[%i] of the 9 regions round the streamer spawned, [%i] not at 0", zox_tst_region_lods_first, zox_tst_region_lods_first_off);
    zox_tst_check(zox_tst_region_lods_stage == 1, "the streamer never moved on");
    if (!zox_valid(terrain) || !zox_tst_region_lods_stage) {
        return;
    }
    const int lods[7] = { 2, 2, 1, 1, 0, 0, 0 };    // regions x -1 to 5
    for (int i = 0; i < 7; i++) {
        const int lod = zox_tst_region_lod(world, terrain, i - 1);
        zox_tst_check(lod == lods[i], "region [%i 0] is at lod [%i], not [%i]", i - 1, lod, lods[i]);
        const entity region = int2_hashmap_get(zox_get(terrain, RegionLinks)->value, (int2) { i - 1, 0 });
        const int off = zox_valid(region) ? zox_tst_region_climate_off(world, terrain, region) : 0;
        zox_tst_check(!off, "region [%i 0] has [%i] cells of another climate, -1 its maps aren't at lod [%i]", i - 1, off, lod);
    }
}

// tst: region_stream, regions loaded out to region_far (sys/area_stream.c) by a streamer that loads no land
//  - its StreamerLevel regions, region_far 3: every region within 3 of its own is there, 49, none past them, no tunks
//  - the continent they are in is there, each region linked to it
//  - it goes a region along x: the 7 new ones come, with the lods of where it is now
//  - run: bash bsh/tst.sh region_stream
#define zox_tst_region_stream_far 3
static entity zox_tst_region_stream_streamer = 0;
static byte zox_tst_region_stream_stage = 0;
static int zox_tst_region_stream_first = 0, zox_tst_region_stream_past = 0;

// the regions there within region_far of one, or past it
static int zox_tst_region_stream_count(ecs* world, entity terrain, int middle, byte past) {
    int count = 0;
    const int most = zox_tst_region_stream_far + 2;
    for (int y = -most; y <= most; y++) for (int x = -most; x <= most; x++) {
        const byte out = int_max(abs(x), abs(y)) > zox_tst_region_stream_far;
        count += out == past && zox_valid(int2_hashmap_get(zox_get(terrain, RegionLinks)->value, (int2) { middle + x, y }));
    }
    return count;
}

byte zox_tst_region_stream_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float region = region_dividor * octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    if (!zox_tst_region_stream_streamer) {
        region_far = zox_tst_region_stream_far;
        zox_tst_region_stream_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { region / 2, 0, region / 2 });
        return 0;
    }
    const int count = zox_tst_region_stream_count(world, terrain, zox_tst_region_stream_stage, 0);
    zox_tst_progress(count + zox_tst_region_stream_stage * 100);
    zox_tst_waiting = "the regions round the streamer";
    if (count < 49 || zox_get(terrain, TerrainSpawnQueue)->count) {
        return 0;
    }
    if (zox_tst_region_stream_stage) {
        return 1;
    }
    zox_tst_region_stream_first = count;
    zox_tst_region_stream_past = zox_tst_region_stream_count(world, terrain, 0, 1);
    zox_setv(zox_tst_region_stream_streamer, Position3D, ((float3) { region * 1.5f, 0, region / 2 }));
    zox_tst_region_stream_stage = 1;
    return 0;
}

void zox_tst_region_stream_check(ecs* world) {
    region_far = 0;
    const entity terrain = zox_tst_world_terrain;
    zox_tst_check(zox_tst_region_stream_first == 49 && !zox_tst_region_stream_past, "[%i] of 49 regions came, [%i] past them",
        zox_tst_region_stream_first, zox_tst_region_stream_past);
    zox_tst_check(zox_tst_region_stream_stage == 1, "the streamer never moved on");
    if (!zox_valid(terrain) || !zox_tst_region_stream_stage) {
        return;
    }
    // the continent they are all in, the world's middle, each region on it (region_unload has a border's)
    const ContinentLinks* continents = zox_get(terrain, ContinentLinks);
    const entity middle = int2_hashmap_get(continents->value, int2_zero);
    int past = 0, off = 0;
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
        past += (x || y) && zox_valid(int2_hashmap_get(continents->value, (int2) { x, y }));
        const entity region = int2_hashmap_get(zox_get(terrain, RegionLinks)->value, (int2) { x, y });
        off += !zox_valid(region) || zox_get_link(world, region, ContinentLink) != middle;
    }
    zox_tst_check(zox_valid(middle) && !past, "continent 0 didn't come, or [%i] past it did", past);
    zox_tst_check(!off, "[%i] of the 9 regions round 0 aren't on it", off);
    const int lods[5] = { 2, 1, 1, 0, 0 };    // regions x -3 to 1, the streamer in 1
    for (int i = 0; i < 5; i++) {
        const int lod = zox_tst_region_lod(world, terrain, i - 3);
        zox_tst_check(lod == lods[i], "region [%i 0] is at lod [%i], not [%i]", i - 3, lod, lods[i]);
    }
    int tunks = 0;
    for (int x = 0; x < region_dividor; x++) {
        tunks += int2_hashmap_has(zox_get(terrain, TunkLinks)->value, (int2) { x, region_dividor / 2 });
    }
    zox_tst_check(!tunks, "[%i] tunks came with them", tunks);
}

// tst: region_unload, regions left behind are deleted, and their continent once none of its regions is left
//  - a streamer that loads no land waits by the line between two continents, then 40 along x (another
//    continent), then one more: a continent still with regions as it was left goes at the next move
//  - run: bash bsh/tst.sh region_unload
static entity zox_tst_region_unload_streamer = 0;
static byte zox_tst_region_unload_stage = 0;

// the areas there from x low to high, y -2 to 1
static int zox_tst_region_unload_count(ecs* world, const int2_hashmap* areas, int low, int high) {
    int count = 0;
    for (int y = -2; y <= 1; y++) for (int x = low; x <= high; x++) {
        count += zox_valid(int2_hashmap_get(areas, (int2) { x, y }));
    }
    return count;
}

byte zox_tst_region_unload_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float region = region_dividor * octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    const int middles[] = { continent_dividor / 2, 56, 57 };    // the first by the line between continents 0 and 1
    const int middle = middles[zox_tst_region_unload_stage];
    if (!zox_tst_region_unload_streamer) {
        zox_tst_region_unload_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { region * (middle + 0.5f), 0, region / 2 });
        return 0;
    }
    zox_tst_waiting = "the regions round the streamer";
    const int2_hashmap* regions = zox_get(terrain, RegionLinks)->value;
    const int count = zox_tst_region_unload_count(world, regions, middle - 1, middle + 1);
    zox_tst_progress(count + zox_tst_region_unload_stage * 100);
    if (count < 9 || zox_get(terrain, TerrainSpawnQueue)->count) {
        return 0;
    }
    const int2_hashmap* continents = zox_get(terrain, ContinentLinks)->value;
    if (zox_tst_region_unload_stage == 0) {
        zox_tst_check(zox_tst_region_unload_count(world, continents, 0, 1) == 2, "the 2 continents by the line didn't come");
    } else if (zox_tst_region_unload_stage == 2) {
        const int left = zox_tst_region_unload_count(world, regions, middles[0] - 2, middles[0] + 2);
        const int left_continents = zox_tst_region_unload_count(world, continents, 0, 1);
        zox_tst_check(!left, "[%i] regions stayed 40 behind", left);
        zox_tst_check(!left_continents, "[%i] continents stayed with no regions", left_continents);
        zox_tst_check(zox_tst_region_unload_count(world, continents, 2, 2) == 1, "the continent it's on isn't there");
        return 1;
    }
    zox_tst_region_unload_stage++;
    zox_setv(zox_tst_region_unload_streamer, Position3D, ((float3) { region * (middles[zox_tst_region_unload_stage] + 0.5f), 0, region / 2 }));
    return 0;
}
