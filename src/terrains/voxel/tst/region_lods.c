// tst: region_lods, regions simulated coarser the further their closest streamer is (sys/region_lods.c)
//  - world_only's terrain, a streamer in region 0, 0: every region the stream spawned is at 0 (its own, those next to it)
//  - it goes 4 regions along x, then the regions by it are at 0, those 2 and 3 away at 1, 4 and 5 away at 2
//  - run: bash bsh/tst.sh region_lods
#define zox_tst_region_lods_moved 4
static byte zox_tst_region_lods_stage = 0;
static entity zox_tst_region_lods_streamer = 0;
static int zox_tst_region_lods_first = 0, zox_tst_region_lods_first_off = 0;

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
        zox_setv(zox_tst_region_lods_streamer, StreamerLevel, 1);
        return 0;
    }
    const RegionLinks* regions = zox_get(terrain, RegionLinks);
    zox_tst_progress(zox_get(terrain, TerrainSpawnQueue)->count + zox_tst_region_lods_stage * 100000);
    zox_tst_waiting = "the streamer's regions and their lods";
    const int here = zox_tst_region_lods_stage * zox_tst_region_lods_moved;
    if (!zox_valid(int2_hashmap_get(regions->value, (int2) { here + 1, 0 })) || zox_has(terrain, UpdateRegionLods) ||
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
    zox_setv(zox_tst_region_lods_streamer, Position3D, ((float3) { region * (zox_tst_region_lods_moved + 0.5f), 0, region / 2 }));
    zox_tst_region_lods_stage = 1;
    return 0;
}

void zox_tst_region_lods_check(ecs* world) {
    const entity terrain = zox_tst_world_terrain;
    zox_tst_check(zox_tst_region_lods_first == 9 && !zox_tst_region_lods_first_off,
        "[%i] of the 9 regions round the streamer spawned, [%i] not at 0", zox_tst_region_lods_first, zox_tst_region_lods_first_off);
    zox_tst_check(zox_tst_region_lods_stage == 1, "the streamer never moved on");
    if (!zox_valid(terrain) || !zox_tst_region_lods_stage) {
        return;
    }
    const int lods[7] = { 2, 2, 1, -1, 0, 0, 0 };    // regions x -1 to 5, 2 never streamed (-1: missing)
    for (int i = 0; i < 7; i++) {
        const int lod = zox_tst_region_lod(world, terrain, i - 1);
        zox_tst_check(lod == lods[i], "region [%i 0] is at lod [%i], not [%i]", i - 1, lod, lods[i]);
    }
}
