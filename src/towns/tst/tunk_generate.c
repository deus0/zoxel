// tst: tunk_generate, a tunk's maps go through every module's work in order (src/_/fun/generate.c), a raised lod
//  held till they're done then made again
//  - the explicit world's terrain (world_only.c, no player or streaming), a region made first (empty ones round it),
//    then a tunk in it a lod under the terrain's given core Generating: each module's observer adds its work tag
//    and counts it
//  - at once: all 5 tags (GenerateBiomes, GenerateHeights, GenerateVegetation, GenerateMountains, GenerateTowns),
//    its counter 5; then its lod raised as the stream does while it generates (SimulationLod, TunkLodPending)
//  - order: heights and vegetation after biomes, mountains after both, towns after mountains (each query's excludes)
//  - the raise: its first maps made at the old lod, then its work back once (tunks/sys/stack_trigger.c), done at
//    the new lod with a height map that size
//  - done: no tags, its counter 0, no Generating or TunkLodPending
//  - run: bash bsh/tst.sh tunk_generate
#define zox_tst_tkg_seed 4242
#define zox_tst_tkg_tags 5
static entity zox_tst_tkg_region = 0;
static entity zox_tst_tkg_tunk = 0;
static byte zox_tst_tkg_depth = 0;
static int zox_tst_tkg_frames = 0;
static byte zox_tst_tkg_counter_start = 0, zox_tst_tkg_tags_start = 0;
static int zox_tst_tkg_gone[zox_tst_tkg_tags];    // the frame each tag first went, 0 till then
static int zox_tst_tkg_back = 0;                 // the frame its work came back (the held lod), 0 till then
static int zox_tst_tkg_lod_first = -1;           // its lod when its first maps were done

static inline entity zox_tst_tkg_tag(byte i) {
    const entity tags[zox_tst_tkg_tags] = { zox_id(GenerateBiomes), zox_id(GenerateHeights), zox_id(GenerateVegetation),
        zox_id(GenerateMountains), zox_id(GenerateTowns) };
    return tags[i];
}

// a region and the 8 round it, as the stream spawns them (a tunk's highways look into them, towns/fun/highways.c), not
//  generating yet: the middle one
entity zox_tst_regions(ecs* world, entity terrain, int2 middle, uint seed) {
    const int length = octree_size(zox_getv(terrain, NodeDepth)) * region_dividor;
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
        const int2 position = int2_add(middle, (int2) { x, y });
        const entity region = spawn_region(world, prefab_region, terrain, seed + x * 31 + y, position,
            int2_one, int2_scale1(position, length), int2_single(length));
        int2_hashmap_add(zox_getm(terrain, RegionLinks)->value, position, region);
    }
    return int2_hashmap_get(zox_get(terrain, RegionLinks)->value, middle);
}

byte zox_tst_tunk_generate_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const int2 region_position = { 3, -2 };
    if (!zox_tst_tkg_region) {
        zox_tst_tkg_region = zox_tst_regions(world, terrain, region_position, zox_tst_tkg_seed);
        zox_tst_generate_from(world, zox_tst_tkg_region, NULL, 0);
        zox_tst_waiting = "its region";
        return 0;
    }
    if (zox_has(zox_tst_tkg_region, Generating)) {
        return ++zox_tst_tkg_frames > 300;
    }
    const entity tunk = zox_tst_tkg_tunk;
    if (!tunk) {
        zox_tst_tkg_frames = 0;
        zox_tst_tkg_depth = zox_getv(terrain, NodeDepth);
        const int2 position = int2_add(int2_scale1(region_position, region_dividor), (int2) { 5, 7 });
        zox_tst_tkg_tunk = spawn_tunk(world, prefab_tunk2, terrain, zox_tst_tkg_region, position, 0, zox_tst_tkg_depth - 1);
        zox_add(zox_tst_tkg_tunk, Generating);
        zox_tst_tkg_counter_start = zox_getv(zox_tst_tkg_tunk, GenerateCounter);
        for (byte i = 0; i < zox_tst_tkg_tags; i++) {
            zox_tst_tkg_tags_start += zox_has_id(zox_tst_tkg_tunk, zox_tst_tkg_tag(i));
        }
        // its lod raised while it generates (terrains/voxel/sys/stream.c)
        zox_setv(zox_tst_tkg_tunk, SimulationLod, 0);
        zox_add(zox_tst_tkg_tunk, TunkLodPending);
        zox_tst_waiting = "the tunk's modules' work";
        return 0;
    }
    zox_tst_tkg_frames++;
    zox_tst_progress(zox_tst_tkg_frames);
    byte all_gone = 1;
    for (byte i = 0; i < zox_tst_tkg_tags; i++) {
        const byte has = zox_has_id(tunk, zox_tst_tkg_tag(i));
        if (!zox_tst_tkg_gone[i] && !has) {
            zox_tst_tkg_gone[i] = zox_tst_tkg_frames;
        }
        if (zox_tst_tkg_gone[i] && has && !zox_tst_tkg_back) {
            zox_tst_tkg_back = zox_tst_tkg_frames;
        }
        all_gone &= zox_tst_tkg_gone[i] != 0;
    }
    if (all_gone && zox_tst_tkg_lod_first < 0) {
        zox_tst_tkg_lod_first = zox_getv(tunk, TunkLod);
    }
    return (!zox_has(tunk, Generating) && !zox_has(tunk, TunkLodPending) && zox_tst_tkg_back) || zox_tst_tkg_frames > 300;
}

void zox_tst_tunk_generate_check(ecs* world) {
    const entity tunk = zox_tst_tkg_tunk;
    zox_tst_check(zox_valid(tunk), "no tunk spawned, its region never done");
    if (!zox_valid(tunk)) {
        return;
    }
    const int* gone = zox_tst_tkg_gone;
    const byte lod = zox_getv(tunk, TunkLod);
    const byte made = made_HeightMap(zox_get(tunk, HeightMap), lod);
    zox_log("[tst] [metric] tunk_generate counter [%i] tags [%i] at start, frames [%i], tags gone at frames: biomes [%i] "
        "heights [%i] vegetation [%i] mountains [%i] towns [%i], back at [%i]", zox_tst_tkg_counter_start,
        zox_tst_tkg_tags_start, zox_tst_tkg_frames, gone[0], gone[1], gone[2], gone[3], gone[4], zox_tst_tkg_back);
    zox_log("[tst] [metric] tunk_generate lod first [%i] then [%i] of [%i], height map made [%i]", zox_tst_tkg_lod_first, lod,
        zox_tst_tkg_depth, made);
    // every module's work
    zox_tst_check(zox_tst_tkg_counter_start == zox_tst_tkg_tags, "its counter began at [%i], not a count a module [%i]",
        zox_tst_tkg_counter_start, zox_tst_tkg_tags);
    zox_tst_check(zox_tst_tkg_tags_start == zox_tst_tkg_tags, "[%i] of [%i] modules added their work",
        zox_tst_tkg_tags_start, zox_tst_tkg_tags);
    for (byte i = 0; i < zox_tst_tkg_tags; i++) {
        zox_tst_check(gone[i], "[%s]'s work never ended", zox_get_name(zox_tst_tkg_tag(i)));
        zox_tst_check(!zox_has_id(tunk, zox_tst_tkg_tag(i)), "[%s]'s work still there at the end", zox_get_name(zox_tst_tkg_tag(i)));
    }
    // its order
    zox_tst_check(gone[1] > gone[0] && gone[2] > gone[0], "heights [%i] or vegetation [%i] ended with or before its "
        "biomes [%i]", gone[1], gone[2], gone[0]);
    zox_tst_check(gone[3] > gone[1] && gone[3] > gone[2], "its mountains [%i] ended with or before its heights [%i] or "
        "vegetation [%i]", gone[3], gone[1], gone[2]);
    zox_tst_check(gone[4] > gone[3], "its towns [%i] ended with or before its mountains [%i]", gone[4], gone[3]);
    // the held lod
    zox_tst_check(zox_tst_tkg_lod_first == zox_tst_tkg_depth - 1, "its first maps were made at lod [%i], not its old [%i]",
        zox_tst_tkg_lod_first, zox_tst_tkg_depth - 1);
    zox_tst_check(zox_tst_tkg_back, "its work never came back for its raised lod");
    zox_tst_check(lod == zox_tst_tkg_depth, "it ended at lod [%i], not its raised [%i]", lod, zox_tst_tkg_depth);
    zox_tst_check(made, "its height map isn't its raised lod's [%i]", lod);
    // its end
    zox_tst_check(!zox_getv(tunk, GenerateCounter), "its counter ended at [%i], not 0", zox_getv(tunk, GenerateCounter));
    zox_tst_check(!zox_has(tunk, Generating) && !zox_has(tunk, TunkLodPending), "still Generating [%i] or its lod held "
        "[%i] after [%i] frames", zox_has(tunk, Generating), zox_has(tunk, TunkLodPending), zox_tst_tkg_frames);
}

void zox_tsts_tunk_generate(ecs* world) {
    zox_tst_add("tunk_generate", zox_tst_tunk_generate_ready, zox_tst_tunk_generate_check, 60);
    zox_tst_set_setup("tunk_generate", NULL, 1);
}
