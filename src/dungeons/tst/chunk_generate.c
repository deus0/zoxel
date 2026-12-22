// tst: chunk_generate, a terrain chunk goes through every module's work in order (src/_/fun/generate.c), its light
//  last, and a loaded one through its light alone
//  - the explicit world's terrain (world_only.c, no player or streaming), a region (empty ones round it) and a tunk
//    in it made first, then two chunks of the terrain's (prefab_chunk_terrain, sunny) in the tunk: core Generating
//    once each is initialized (terrains/voxel/sys/render_depth.c), each module's observer adding its tag
//  - G: its tags (GenerateLandfill, GenerateCaves, GenerateVegetation, GenerateTowns, GenerateDungeons, GenerateChunkLight,
//    GenerateChunkSunlit), its counter 7 at most; each ended after the one before (each query's excludes, the light
//    once it's all that's left)
//  - L: Loaded (as its save loaded, chunks3/io/sys/load.c): its light tags alone, no voxel step
//  - R: a depth coarser, in a tunk of its own at that lod, raised to full (as the stream does) once R's landfill is done:
//    its vegetation waits for the tunk's maps, then reads them finer than it (its map index was past them, two_streamers)
//  - done: no tags, their counters 0, no Generating
//  - run: bash bsh/tst.sh chunk_generate
#define zox_tst_cg_seed 4242
#define zox_tst_cg_tags 7
static entity zox_tst_cg_region = 0, zox_tst_cg_tunk = 0, zox_tst_cg_chunk = 0, zox_tst_cg_loaded = 0;
static entity zox_tst_cg_raised = 0, zox_tst_cg_raised_tunk = 0;
// frames: R's tunk raised, its maps done, R's vegetation done
static int zox_tst_cg_raised_at = 0, zox_tst_cg_maps_at = 0, zox_tst_cg_raised_vegetated = 0;
static int zox_tst_cg_frames = 0;
static byte zox_tst_cg_counter_most = 0, zox_tst_cg_loaded_most = 0;
static int zox_tst_cg_seen[zox_tst_cg_tags];    // the frame each tag was first there, 0 till then
static int zox_tst_cg_gone[zox_tst_cg_tags];    // the frame each tag went after it was there
static byte zox_tst_cg_loaded_voxel_steps = 0;  // L's voxel step tags seen

static inline entity zox_tst_cg_tag(byte i) {
    const entity tags[zox_tst_cg_tags] = { zox_id(GenerateLandfill), zox_id(GenerateCaves), zox_id(GenerateVegetation), zox_id(GenerateTowns),
        zox_id(GenerateDungeons), zox_id(GenerateChunkLight), zox_id(GenerateChunkSunlit) };
    return tags[i];
}

static inline entity zox_tst_cg_spawn(ecs* world, entity terrain, entity tunk, int y, byte loaded) {
    const int2 tunk_position = zox_getv(tunk, TunkPosition);
    const int3 position = { tunk_position.x, y, tunk_position.y };
    const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_terrain, terrain, position,
        zox_getv(tunk, TunkLod));
    zox_setv(chunk, ChunkEntities, 0);
    zox_add(chunk, SunnyChunk);
    zox_set_link(world, chunk, TunkLink, tunk);
    if (loaded) {
        zox_add(chunk, Loaded);
    }
    return chunk;
}

byte zox_tst_chunk_generate_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const int2 region_position = { 3, -2 };
    const int2 tunk_position = int2_add(int2_scale1(region_position, region_dividor), (int2) { 5, 7 });
    if (!zox_tst_cg_region) {
        // the regions round it (empty) as the stream spawns them, for its highways (towns/fun/highways.c)
        const int length = octree_size(zox_getv(terrain, NodeDepth)) * region_dividor;
        for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) {
            const int2 position = int2_add(region_position, (int2) { x, y });
            const entity region = spawn_region(world, prefab_region, terrain, zox_tst_cg_seed + x * 31 + y, position,
                int2_one, int2_scale1(position, length), int2_single(length));
            int2_hashmap_add(zox_getm(terrain, RegionLinks)->value, position, region);
            if (!x && !y) {
                zox_tst_cg_region = region;
            }
        }
        zox_tst_generate_from(world, zox_tst_cg_region, NULL, 0);
        zox_tst_waiting = "its region";
        return 0;
    }
    if (zox_has(zox_tst_cg_region, Generating)) {
        return ++zox_tst_cg_frames > 300;
    }
    if (!zox_tst_cg_tunk) {
        zox_tst_cg_tunk = spawn_tunk(world, prefab_tunk2, terrain, zox_tst_cg_region, tunk_position, 0,
            zox_getv(terrain, NodeDepth));
        zox_add(zox_tst_cg_tunk, Generating);
        zox_tst_cg_raised_tunk = spawn_tunk(world, prefab_tunk2, terrain, zox_tst_cg_region, int2_add(tunk_position, (int2) { 1, 0 }),
            0, zox_getv(terrain, NodeDepth) - 1);
        zox_add(zox_tst_cg_raised_tunk, Generating);
        zox_tst_waiting = "their tunks";
        return 0;
    }
    if (!zox_tst_cg_chunk && (zox_has(zox_tst_cg_tunk, Generating) || zox_has(zox_tst_cg_raised_tunk, Generating))) {
        return ++zox_tst_cg_frames > 300;
    }
    if (!zox_tst_cg_chunk) {
        zox_tst_cg_frames = 0;
        zox_tst_cg_chunk = zox_tst_cg_spawn(world, terrain, zox_tst_cg_tunk, render_distance_y, 0);
        zox_tst_cg_loaded = zox_tst_cg_spawn(world, terrain, zox_tst_cg_tunk, render_distance_y - 1, 1);
        zox_tst_cg_raised = zox_tst_cg_spawn(world, terrain, zox_tst_cg_raised_tunk, render_distance_y, 0);
        zox_tst_waiting = "the chunks' modules' work";
        return 0;
    }
    zox_tst_cg_frames++;
    zox_tst_progress(zox_tst_cg_frames);
    const entity chunk = zox_tst_cg_chunk;
    for (byte i = 0; i < zox_tst_cg_tags; i++) {
        const byte has = zox_has_id(chunk, zox_tst_cg_tag(i));
        if (has && !zox_tst_cg_seen[i]) {
            zox_tst_cg_seen[i] = zox_tst_cg_frames;
        }
        if (!has && zox_tst_cg_seen[i] && !zox_tst_cg_gone[i]) {
            zox_tst_cg_gone[i] = zox_tst_cg_frames;
        }
        if (i < 5) {
            zox_tst_cg_loaded_voxel_steps += zox_has_id(zox_tst_cg_loaded, zox_tst_cg_tag(i));
        }
    }
    zox_tst_cg_counter_most = byte_max(zox_tst_cg_counter_most, zox_getv(chunk, GenerateCounter));
    zox_tst_cg_loaded_most = byte_max(zox_tst_cg_loaded_most, zox_getv(zox_tst_cg_loaded, GenerateCounter));
    const entity raised = zox_tst_cg_raised, raised_tunk = zox_tst_cg_raised_tunk;
    if (!zox_tst_cg_raised_at) {
        if (zox_has(raised, GenerateVegetation) && !zox_has(raised, GenerateLandfill)) {
            zox_setv(raised_tunk, TunkLod, zox_getv(terrain, NodeDepth));
            zox_add(raised_tunk, Generating);
            zox_tst_cg_raised_at = zox_tst_cg_frames;
        }
    } else {
        if (!zox_tst_cg_maps_at && !zox_has(raised_tunk, Generating)) {
            zox_tst_cg_maps_at = zox_tst_cg_frames;
        }
        if (!zox_tst_cg_raised_vegetated && !zox_has(raised, GenerateVegetation)) {
            zox_tst_cg_raised_vegetated = zox_tst_cg_frames;
        }
    }
    const byte started = zox_tst_cg_counter_most && zox_tst_cg_loaded_most;
    return (started && !zox_has(chunk, Generating) && !zox_has(zox_tst_cg_loaded, Generating) &&
        zox_tst_cg_raised_at && !zox_has(raised, Generating)) ||
        zox_tst_cg_frames > 300;
}

void zox_tst_chunk_generate_check(ecs* world) {
    const entity chunk = zox_tst_cg_chunk;
    zox_tst_check(zox_valid(chunk) && zox_valid(zox_tst_cg_loaded), "no chunks spawned, its region or tunk never done");
    if (!zox_valid(chunk) || !zox_valid(zox_tst_cg_loaded)) {
        return;
    }
    const int* seen = zox_tst_cg_seen;
    const int* gone = zox_tst_cg_gone;
    zox_log("[tst] [metric] chunk_generate counter at most [%i] (loaded [%i]), frames [%i], tags seen at frames: "
        "landfill [%i] caves [%i] vegetation [%i] towns [%i] dungeons [%i] light [%i] sunlit [%i]", zox_tst_cg_counter_most,
        zox_tst_cg_loaded_most, zox_tst_cg_frames, seen[0], seen[1], seen[2], seen[3], seen[4], seen[5], seen[6]);
    zox_log("[tst] [metric] chunk_generate tags gone at frames: landfill [%i] caves [%i] vegetation [%i] towns [%i] dungeons [%i] "
        "light [%i] sunlit [%i]", gone[0], gone[1], gone[2], gone[3], gone[4], gone[5], gone[6]);
    // every module's work
    zox_tst_check(zox_tst_cg_counter_most == zox_tst_cg_tags, "its counter was [%i] at most, not a count a tag [%i]",
        zox_tst_cg_counter_most, zox_tst_cg_tags);
    for (byte i = 0; i < zox_tst_cg_tags; i++) {
        zox_tst_check(seen[i] && gone[i], "[%s]'s work seen at [%i], ended at [%i]", zox_get_name(zox_tst_cg_tag(i)),
            seen[i], gone[i]);
    }
    // its order: each voxel step a frame after the one before (its exclude waits on the merge), its light once
    //  they're all done (the same frame as the last: its phase is after theirs), its sunlit after it
    for (byte i = 1; i < zox_tst_cg_tags; i++) {
        const byte light = i == 5;
        zox_tst_check(light ? gone[i] >= gone[i - 1] : gone[i] > gone[i - 1], "[%s] ended at frame [%i], before or "
            "with [%s] at [%i]", zox_get_name(zox_tst_cg_tag(i)), gone[i], zox_get_name(zox_tst_cg_tag(i - 1)), gone[i - 1]);
    }
    // the loaded chunk: its light alone
    zox_tst_check(!zox_tst_cg_loaded_voxel_steps, "the loaded chunk had voxel steps [%i] times", zox_tst_cg_loaded_voxel_steps);
    zox_tst_check(zox_tst_cg_loaded_most == 2, "the loaded chunk's counter was [%i] at most, not its light's 2",
        zox_tst_cg_loaded_most);
    // R: its vegetation after its tunk's maps were made again, at its own depth, nothing read past them
    zox_tst_check(zox_tst_cg_raised_at && zox_tst_cg_maps_at && zox_tst_cg_raised_vegetated >= zox_tst_cg_maps_at,
        "the raised tunk's chunk vegetated at frame [%i], its tunk raised at [%i], its maps done at [%i]",
        zox_tst_cg_raised_vegetated, zox_tst_cg_raised_at, zox_tst_cg_maps_at);
    zox_tst_check(zox_getv(zox_tst_cg_raised, NodeDepth) == zox_getv(zox_tst_cg_raised_tunk, TunkLod) - 1 &&
        !zox_has(zox_tst_cg_raised, Generating), "the raised tunk's chunk at depth [%i], generating [%i]",
        zox_getv(zox_tst_cg_raised, NodeDepth), zox_has(zox_tst_cg_raised, Generating));
    zox_tst_check(zox_log_errors_count == zox_tst_errors_start, "[%u] errors logged as they generated",
        zox_log_errors_count - zox_tst_errors_start);
    // their end
    zox_tst_check(!zox_getv(chunk, GenerateCounter) && !zox_getv(zox_tst_cg_loaded, GenerateCounter),
        "counters ended at [%i] and [%i], not 0", zox_getv(chunk, GenerateCounter), zox_getv(zox_tst_cg_loaded, GenerateCounter));
    zox_tst_check(!zox_has(chunk, Generating) && !zox_has(zox_tst_cg_loaded, Generating),
        "still Generating [%i] [%i] after [%i] frames", zox_has(chunk, Generating), zox_has(zox_tst_cg_loaded, Generating),
        zox_tst_cg_frames);
}

void zox_tsts_chunk_generate() {
    zox_tst_add("chunk_generate", zox_tst_chunk_generate_ready, zox_tst_chunk_generate_check, 60);
    zox_tst_set_setup("chunk_generate", NULL, 1);
}
