// tst: cave_carve, chunks carving their region's worms as they generate (cave_chunk_system)
//  - bare entities: a terrain (16 block chunks), a region (no Region tag: nothing plans it) with one worm made by hand, two
//    segments along the world's bottom from one chunk up into the next, a tunk linked to it, chunks all stone
//  - L and R: neighbours, carved apart; A: L again; D: L at a lod (8 voxels a side); S: a loaded one
//  - while the region's generating they wait, all stone; once it's done every voxel is as the segments say
//    (cave_voxel_open), so L and R agree at their border, A is as L, the world's bottom row still stone
//  - S has no caves to carve and stays stone
//  - the antithesis: without its second segment, R isn't as the same check says
//  - run: bash bsh/tst.sh cave_carve
enum { zox_tst_cc_l, zox_tst_cc_r, zox_tst_cc_a, zox_tst_cc_d, zox_tst_cc_s, zox_tst_cc_count };
static entity zox_tst_cc_terrain, zox_tst_cc_region, zox_tst_cc_tunk;
static entity zox_tst_cc_chunks[zox_tst_cc_count];
static CaveSegments zox_tst_cc_worm;
static int zox_tst_cc_frames, zox_tst_cc_early;

static entity zox_tst_cc_chunk(ecs* world, int x, byte depth, byte loaded) {
    const entity e = zox_new();
    zox_add(e, TerrainChunk);
    zox_set_parent(world, e, zox_tst_cc_terrain);
    zox_setv(e, NodeDepth, depth);
    zox_setv(e, ChunkPosition, ((int3) { x, -render_distance_y, 0 }));
    initialize_voxel_lock(world, e);
    zox_add(e, VoxelNode);
    octree_create(zox_getm(e, VoxelNode), sizeof(VoxelNode), 1);
    zox_set_link(world, e, TunkLink, zox_tst_cc_tunk);
    if (loaded) {
        zox_add(e, Loaded);
    }
    const entity done[] = { zox_id(GenerateLandfill) };
    zox_tst_generate_from(world, e, done, 1);
    return e;
}

// a chunk's voxels unlike what the segments say, open counts its air
static int zox_tst_cc_wrong(ecs* world, entity chunk, const CaveSegments* segments, int* open) {
    const byte depth = zox_getv(chunk, NodeDepth), length = octree_size(depth), blocks = octree_size(4 - depth);
    const int3 origin = int3_scale(zox_getv(chunk, ChunkPosition), 16);
    const VoxelNode* node = zox_get(chunk, VoxelNode);
    int wrong = 0;
    *open = 0;
    byte3 p;
    for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
        const byte air = !getv_VoxelNode(node, depth, p);
        const int3 low = int3_add(origin, int3_scale(byte3_to_int3(p), blocks));
        wrong += air != (p.y && cave_voxel_open(segments, low, blocks));
        *open += air;
    }
    return wrong;
}

static byte zox_tst_cave_carve_ready(ecs* world) {
    if (!zox_tst_cc_terrain) {
        const float y = -render_distance_y * 16;
        zox_tst_cc_terrain = zox_new();
        zox_setv(zox_tst_cc_terrain, NodeDepth, 4);
        zox_tst_cc_region = zox_new();
        zox_add(zox_tst_cc_region, Generating);
        add_to_CaveSegments(&zox_tst_cc_worm, (CaveSegment) { { 6, y + 2, 7 }, { 14, y + 3, 8 }, 3.2f });
        add_to_CaveSegments(&zox_tst_cc_worm, (CaveSegment) { { 14, y + 3, 8 }, { 24, y + 9, 6 }, 4.1f });
        spawn_cave_worm(world, prefab_cave_worm, zox_tst_cc_region, &zox_tst_cc_worm, 0);
        zox_tst_cc_tunk = zox_new();
        zox_set_link(world, zox_tst_cc_tunk, RegionLink, zox_tst_cc_region);
        for (byte i = 0; i < zox_tst_cc_count; i++) {
            zox_tst_cc_chunks[i] = zox_tst_cc_chunk(world, i == zox_tst_cc_r, i == zox_tst_cc_d ? 3 : 4, i == zox_tst_cc_s);
        }
        zox_tst_waiting = "frames while the region generates";
        return 0;
    }
    if (zox_has(zox_tst_cc_region, Generating)) {
        if (++zox_tst_cc_frames < 4) {
            return 0;
        }
        int open;
        zox_tst_cc_wrong(world, zox_tst_cc_chunks[zox_tst_cc_l], &zox_tst_cc_worm, &open);
        zox_tst_cc_early = open + !zox_has(zox_tst_cc_chunks[zox_tst_cc_l], GenerateCaves);
        zox_remove(zox_tst_cc_region, Generating);
        zox_tst_waiting = "the chunks carved";
        return 0;
    }
    for (byte i = 0; i < zox_tst_cc_count; i++) {
        if (zox_has(zox_tst_cc_chunks[i], GenerateCaves)) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_cave_carve_check(ecs* world) {
    int open[zox_tst_cc_count], wrong[zox_tst_cc_count];
    for (byte i = 0; i < zox_tst_cc_count; i++) {
        wrong[i] = zox_tst_cc_wrong(world, zox_tst_cc_chunks[i], &zox_tst_cc_worm, &open[i]);
    }
    zox_log("[tst] [metric] cave_carve open voxels: L [%i] R [%i] A [%i] D at a lod [%i] S loaded [%i]", open[0], open[1],
        open[2], open[3], open[4]);
    zox_tst_check(!zox_tst_cc_early, "L carved while its region was still generating");
    for (byte i = 0; i < zox_tst_cc_s; i++) {
        zox_tst_check(open[i] && !wrong[i], "chunk [%i] has [%i] voxels unlike its worm, [%i] open", i, wrong[i], open[i]);
    }
    zox_tst_check(open[zox_tst_cc_a] == open[zox_tst_cc_l], "L made again has [%i] open, not [%i]", open[zox_tst_cc_a], open[zox_tst_cc_l]);
    zox_tst_check(!open[zox_tst_cc_s], "the loaded chunk was carved, [%i] open", open[zox_tst_cc_s]);
    int ignored;
    const CaveSegments first = { .length = 1, .value = zox_tst_cc_worm.value };
    zox_tst_check(zox_tst_cc_wrong(world, zox_tst_cc_chunks[zox_tst_cc_r], &first, &ignored), "R is the same without its segment");
    dispose_CaveSegments(&zox_tst_cc_worm);
}
