// tst: vode_links_unload, a wide and a tall block vox across chunk edges unloaded and reloaded, their parts still found
//  - the all air chunk fixture (air_chunk.c, no player): A the middle chunk, B its +x neighbour, C the one under it
//  - the fixture's own blocks (vox_blocks.c, no realm content): the wide one's base in A at its +x edge, its filler
//    in B (as a bed); the tall one's base in C at its top, its filler in A (as a door)
//  - unloads A, B, C then reloads C, B, A; then unloads C, B, A and reloads A, B, C (chunk3_unload, then spawned
//    again: their saves load); after each step, state only (no timing): a loaded base's voxel and its block vox
//    (chunk_voxel_link), a loaded filler's block data back to its base, the base from the filler (multi_block_base_at),
//    and no dangling links (each link to a valid entity, each block vox child found by its voxel)
//  - the saves hold the edits (loaded straight from file before the first unload)
//  - last: removing the wide one's filler (in B) takes its base and block vox, the tall one's (in A) its base in C
//  - run: bash bsh/tst.sh vode_links_unload
#define zox_tst_vl_chunks_max 4
#define zox_tst_vl_parts 2
#define zox_tst_vl_steps 12
byte zox_tst_vl_stage = 0;
int zox_tst_vl_frames = 0;
int zox_tst_vl_step = 0;
int3 zox_tst_vl_chunk_at[zox_tst_vl_chunks_max];
byte zox_tst_vl_chunks = 3;  // the chunks its parts are in
int3 zox_tst_vl_base[zox_tst_vl_parts], zox_tst_vl_filler[zox_tst_vl_parts];
byte zox_tst_vl_value[zox_tst_vl_parts], zox_tst_vl_filler_value[zox_tst_vl_parts];
entity zox_tst_vl_vode[zox_tst_vl_parts];
// each step a chunk (0 A, 1 B, 2 C), unloaded (+0) or reloaded (+3)
const byte zox_tst_vl_order[zox_tst_vl_steps] = { 0, 1, 2, 5, 4, 3, 2, 1, 0, 3, 4, 5 };
const char* zox_tst_vl_names[] = { "wide", "tall" };

static inline entity zox_tst_vl_chunk(ecs* world, byte i) {
    return int3_hashmap_get(zox_get(zox_tst_world_terrain, ChunkLinks)->value, zox_tst_vl_chunk_at[i]);
}

static inline entity zox_tst_vl_local(ecs* world, int3 block, byte3* local) {
    return terrain_chunk_local(world, zox_tst_world_terrain, block, local);
}

static inline entity zox_tst_vl_vode_at(ecs* world, int3 block) {
    byte3 local;
    const entity chunk = zox_tst_vl_local(world, block, &local);
    return chunk ? chunk_voxel_link(world, chunk, local) : 0;
}

static inline byte zox_tst_vl_busy(ecs* world, entity chunk) {
    return zox_has(chunk, PreInitialize) || zox_has(chunk, FindNeighbors) || zox_has(chunk, VoxelNodeDirty) ||
        zox_has(chunk, Generating) || zox_chunk_lighting_busy(world, chunk);
}

// a chunk spawned as the fixture's are: it loads its save
static inline entity zox_tst_vl_spawn(ecs* world, int3 position) {
    const entity terrain = zox_tst_world_terrain;
    const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_terrain, terrain, position, zox_getv(terrain, NodeDepth));
    zox_setv(chunk, ChunkEntities, 0);
    zox_setv(chunk, ChunkLodDirty, zox_chunk_lod_dirty_toggle);
    zox_add(chunk, SunnyChunk);
    zox_add(chunk, BottomChunk);
    zox_add(chunk, Loaded);     // its generate steps once initialized: only its light (its voxels its save's)
    return chunk;
}

// block vox children of a chunk, each the one its voxel links to; returns how many, fails counts any that isn't
static inline uint zox_tst_vl_children(ecs* world, entity chunk, uint* fails) {
    uint count = 0;
    iter it = zox_children(world, chunk);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, VoxelLocalPosition) || !zox_get_link(world, e, BlockLink)) {
                continue;
            }
            count++;
            *fails += chunk_voxel_link(world, chunk, zox_getv(e, VoxelLocalPosition)) != e;
        }
    }
    return count;
}

// a part's state, as far as its chunks are loaded: 1 if all there
static inline byte zox_tst_vl_part_ok(ecs* world, byte i, byte log) {
    const entity terrain = zox_tst_world_terrain, realm = zox_tst_world_realm;
    byte3 local;
    const entity base_chunk = zox_tst_vl_local(world, zox_tst_vl_base[i], &local);
    const entity filler_chunk = zox_tst_vl_local(world, zox_tst_vl_filler[i], &local);
    const char* name = zox_tst_vl_names[i];
    byte ok = 1;
    if (base_chunk) {
        const entity vode = zox_tst_vl_vode_at(world, zox_tst_vl_base[i]);
        ok &= terrain_voxel_at(world, terrain, zox_tst_vl_base[i]) == zox_tst_vl_value[i];
        ok &= zox_valid(vode) && zox_get_link(world, vode, BlockLink) == realm_voxel_block(world, realm, zox_tst_vl_value[i]);
        if (log) {
            zox_tst_check(ok, "the %s's base [%i] lost its voxel or block vox [%lu]", name,
                terrain_voxel_at(world, terrain, zox_tst_vl_base[i]), (unsigned long) vode);
        }
    }
    if (filler_chunk) {
        const byte data = terrain_block_data_at(world, terrain, zox_tst_vl_filler[i]);
        const byte back = data && int3_equals(int3_add(zox_tst_vl_filler[i], block_offset_decode(data)), zox_tst_vl_base[i]);
        const byte filled = terrain_voxel_at(world, terrain, zox_tst_vl_filler[i]) == zox_tst_vl_filler_value[i];
        ok &= back && filled;
        if (log) {
            zox_tst_check(back && filled, "the %s's filler [%i] data [%i] doesn't lead back to its base", name,
                terrain_voxel_at(world, terrain, zox_tst_vl_filler[i]), data);
        }
        if (base_chunk) {
            int3 base;
            const entity block = multi_block_base_at(world, terrain, realm, zox_tst_vl_filler[i], &base);
            const byte found = block == realm_voxel_block(world, realm, zox_tst_vl_value[i]) && int3_equals(base, zox_tst_vl_base[i]);
            ok &= found;
            if (log) {
                zox_tst_check(found, "the %s's base wasn't found from its filler", name);
            }
        }
    }
    return ok;
}

// no dangling links: each link to a valid entity, each block vox child its voxel's link, as many as there are links
static inline byte zox_tst_vl_links_ok(ecs* world, byte log) {
    byte ok = 1;
    for (byte c = 0; c < zox_tst_vl_chunks; c++) {
        const entity chunk = zox_tst_vl_chunk(world, c);
        if (!zox_valid(chunk)) {
            continue;
        }
        uint valid, fails = 0;
        const uint count = chunk_voxel_links_count(world, chunk, &valid);
        const uint children = zox_tst_vl_children(world, chunk, &fails);
        const byte good = valid == count && !fails && children == count;
        ok &= good;
        if (log) {
            zox_tst_check(good, "chunk [%i]: [%u] links, [%u] valid, [%u] block vox children, [%u] not their voxel's",
                c, count, valid, children, fails);
        }
    }
    return ok;
}

static inline byte zox_tst_vl_settled(ecs* world) {
    for (byte c = 0; c < zox_tst_vl_chunks; c++) {
        const entity chunk = zox_tst_vl_chunk(world, c);
        if (zox_valid(chunk) && zox_tst_vl_busy(world, chunk)) {
            return 0;
        }
    }
    return zox_tst_vl_part_ok(world, 0, 0) && zox_tst_vl_part_ok(world, 1, 0) && zox_tst_vl_links_ok(world, 0);
}

// the saves hold every part (read straight from their files)
static inline void zox_tst_vl_check_saves(ecs* world) {
    const entity terrain = zox_tst_world_terrain;
    const byte depth = zox_getv(terrain, NodeDepth);
    for (byte i = 0; i < zox_tst_vl_parts * 2; i++) {
        const byte part = i / 2;
        const int3 block = i % 2 ? zox_tst_vl_filler[part] : zox_tst_vl_base[part];
        byte3 local;
        const entity chunk = zox_tst_vl_local(world, block, &local);
        VoxelNode node;
        octree_create(&node, sizeof(VoxelNode), 0);
        BlockDatas datas = { 0 };
        spinlock_init(&datas.lock);
        const byte loaded = load_chunk(world, zox_tst_world_realm, zox_getv(chunk, ChunkPosition), &node, &datas, NULL);
        const byte want = i % 2 ? zox_tst_vl_filler_value[part] : zox_tst_vl_value[part];
        zox_tst_check(loaded && getv_VoxelNode(&node, depth, local) == want && get_block_data(&datas, local),
            "part [%i]'s save: loaded [%i] voxel [%i] (not %i) data [%i]", i, loaded, getv_VoxelNode(&node, depth, local),
            want, get_block_data(&datas, local));
        dispose_BlockDatas(&datas);
        collapse_VoxelNode(&node);
    }
}

// the fixture's wide (part 0) or tall (part 1) block placed at its base, ground under it
static inline void zox_tst_vl_place_one(ecs* world, byte i) {
    const entity terrain = zox_tst_world_terrain, realm = zox_tst_world_realm;
    zox_tst_vl_value[i] = zox_tst_vox_value(world, zox_tst_vox_wide + i);
    zox_tst_vl_filler_value[i] = block_filler_voxel(world, realm, realm_voxel_block(world, realm, zox_tst_vl_value[i]));
    zox_tst_check(zox_tst_place_on(world, terrain, realm, zox_tst_vl_base[i], zox_tst_vl_value[i], 0, zox_tst_vox_ground(world)),
        "the %s wasn't placed", zox_tst_vl_names[i]);
}

static inline byte zox_tst_vl_place(ecs* world, entity air) {
    const entity terrain = zox_tst_world_terrain;
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 a = zox_getv(air, ChunkPosition);
    zox_tst_vl_chunk_at[0] = a;
    zox_tst_vl_chunk_at[1] = (int3) { a.x + 1, a.y, a.z };
    zox_tst_vl_chunk_at[2] = (int3) { a.x, a.y - 1, a.z };
    const int3 origin = { a.x * length, a.y * length, a.z * length };
    zox_tst_vl_base[0] = (int3) { origin.x + length - 1, origin.y + 4, origin.z + 8 };
    zox_tst_vl_filler[0] = (int3) { origin.x + length, origin.y + 4, origin.z + 8 };
    zox_tst_vl_base[1] = (int3) { origin.x + 6, origin.y - 1, origin.z + 8 };
    zox_tst_vl_filler[1] = (int3) { origin.x + 6, origin.y, origin.z + 8 };
    for (byte i = 0; i < zox_tst_vl_parts; i++) {
        zox_tst_check(!terrain_voxel_at(world, terrain, zox_tst_vl_base[i]) && !terrain_voxel_at(world, terrain, zox_tst_vl_filler[i]),
            "the %s's place isn't air", zox_tst_vl_names[i]);
        zox_tst_vl_place_one(world, i);
    }
    for (byte c = 1; c < zox_tst_vl_chunks; c++) {
        zox_setv(zox_tst_vl_chunk(world, c), ChunkLodDirty, zox_chunk_lod_dirty_toggle);
    }
    return 1;
}

// unloads or reloads a step's chunk; the block voxes of an unloaded chunk go with it
static inline void zox_tst_vl_do_step(ecs* world) {
    const byte action = zox_tst_vl_order[zox_tst_vl_step];
    const byte c = action % 3;
    if (action < 3) {
        const entity chunk = zox_tst_vl_chunk(world, c);
        for (byte i = 0; i < zox_tst_vl_parts; i++) {
            byte3 local;
            if (zox_tst_vl_local(world, zox_tst_vl_base[i], &local) == chunk) {
                zox_tst_vl_vode[i] = chunk_voxel_link(world, chunk, local);
            }
        }
        chunk3_unload(world, chunk, zox_getm(zox_tst_world_terrain, ChunkLinks), zox_tst_vl_chunk_at[c], 0);
    } else {
        zox_tst_vl_spawn(world, zox_tst_vl_chunk_at[c]);
    }
}

static inline void zox_tst_vl_check_step(ecs* world) {
    const byte action = zox_tst_vl_order[zox_tst_vl_step];
    zox_log("[tst] step [%i]: %s chunk [%c], settled in [%i] frames", zox_tst_vl_step, action < 3 ? "unloaded" : "reloaded",
        'A' + action % 3, zox_tst_vl_frames);
    zox_tst_vl_part_ok(world, 0, 1);
    zox_tst_vl_part_ok(world, 1, 1);
    zox_tst_vl_links_ok(world, 1);
    for (byte i = 0; i < zox_tst_vl_parts && action < 3; i++) {
        if (zox_tst_vl_vode[i]) {
            zox_tst_check(!zox_valid(zox_tst_vl_vode[i]), "the %s's block vox outlived its unloaded chunk", zox_tst_vl_names[i]);
            zox_tst_vl_vode[i] = 0;
        }
    }
}

// waits for state (a frame cap so a broken one fails with its checks)
static inline byte zox_tst_vl_wait(ecs* world, int frames, int least) {
    return frames < least || (!zox_tst_vl_settled(world) && frames < 300);
}

byte zox_tst_vode_links_unload_ready(ecs* world) {
    // the fixture's chunks unload here: it's asked only till ready
    const entity air = zox_tst_vl_stage ? 0 : zox_tst_air_chunk(world);
    if (!air && !zox_tst_vl_stage) {
        return 0;
    }
    zox_tst_vl_frames++;
    zox_tst_progress(zox_tst_vl_stage * 10000 + zox_tst_vl_step * 1000 + zox_tst_vl_frames);
    if (zox_tst_vl_stage == 0) {
        zox_tst_waiting = "the wide and tall blocks placed across chunk edges";
        if (!zox_tst_vl_place(world, air)) {
            return 1;
        }
        zox_tst_vl_stage = 1;
        zox_tst_vl_frames = 0;
        return 0;
    }
    if (zox_tst_vl_stage == 1) {
        zox_tst_waiting = "the wide and tall blocks' block voxes, and their chunks saved";
        if (zox_tst_vl_wait(world, zox_tst_vl_frames, 30)) {
            return 0;
        }
        zox_tst_vl_part_ok(world, 0, 1);
        zox_tst_vl_part_ok(world, 1, 1);
        zox_tst_vl_links_ok(world, 1);
        zox_tst_vl_check_saves(world);
        zox_tst_vl_stage = 2;
        zox_tst_vl_frames = 0;
        zox_tst_vl_do_step(world);
        return 0;
    }
    if (zox_tst_vl_stage == 2) {
        zox_tst_waiting = "a chunk unloaded or reloaded, its parts found again";
        if (zox_tst_vl_wait(world, zox_tst_vl_frames, 10)) {
            return 0;
        }
        zox_tst_vl_check_step(world);
        zox_tst_vl_frames = 0;
        if (++zox_tst_vl_step < zox_tst_vl_steps) {
            zox_tst_vl_do_step(world);
            return 0;
        }
        for (byte i = 0; i < zox_tst_vl_parts; i++) {
            zox_tst_vl_vode[i] = zox_tst_vl_vode_at(world, zox_tst_vl_base[i]);
            terrain_queue_voxel(world, zox_tst_world_terrain, zox_tst_vl_filler[i], 0, 0);
        }
        zox_tst_vl_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the wide and tall blocks gone, their fillers removed";
    const entity terrain = zox_tst_world_terrain;
    const byte gone = !terrain_voxel_at(world, terrain, zox_tst_vl_base[0]) && !terrain_voxel_at(world, terrain, zox_tst_vl_base[1]) &&
        !zox_valid(zox_tst_vl_vode[0]) && !zox_valid(zox_tst_vl_vode[1]);
    if (!gone && zox_tst_vl_frames < 300) {
        return 0;
    }
    for (byte i = 0; i < zox_tst_vl_parts; i++) {
        zox_tst_check(!terrain_voxel_at(world, terrain, zox_tst_vl_base[i]), "removing the %s's filler left its base", zox_tst_vl_names[i]);
        zox_tst_check(!zox_valid(zox_tst_vl_vode[i]) && !zox_tst_vl_vode_at(world, zox_tst_vl_base[i]),
            "removing the %s's filler left its block vox or link", zox_tst_vl_names[i]);
    }
    zox_tst_vl_links_ok(world, 1);
    zox_tst_vl_stage = 4;
    return 1;
}

void zox_tst_vode_links_unload_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vl_stage == 4, "it stopped at stage [%i] step [%i]", zox_tst_vl_stage, zox_tst_vl_step);
}

void zox_tsts_vode_links(ecs* world) {
    zox_tst_add("vode_links_unload", zox_tst_vode_links_unload_ready, zox_tst_vode_links_unload_check, 300);
    zox_tst_set_setup("vode_links_unload", NULL, 1);
}
