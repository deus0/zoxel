// tst: town_villagers, every town has villagers: each chunk inside a town spawns one at least, its first a villager
//  - a play test (Quest 3) found none in a new world's starting town: a chunk rolled 0 to its rate (min 0), XR's 0 or
//    1, about a third of them villagers
//  - a realm of its own (zox_tst_npc_world), a region with one town of 64 by 64 (its population map by its system), the
//    town's chunks by hand: flat ground, in their spawn zone, linked to the region by a tunk
//  - spawned (sys/spawn.c): each town chunk has a villager standing in the town
//  - town_villagers_xr: the same at XR's lower rate (xr/_.c)
//  - run: bash bsh/tst.sh town_villagers
#define zox_tst_tv_side 2
#define zox_tst_tv_chunks (zox_tst_tv_side * zox_tst_tv_side)
static byte zox_tst_tv_stage = 0;
static int zox_tst_tv_frames = 0, zox_tst_tv_length = 0;
static entity zox_tst_tv_region;
entity zox_tst_tv_chunk[zox_tst_tv_chunks];     // the town's chunks (gam's town_guards looks in them too)

static void zox_tst_town_villagers_xr_setup() {
    character_spawn_rate_max = 2;
}

// the region, its town over the chunks, and the chunks
static inline void zox_tst_tv_spawn(ecs* world, entity terrain) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = zox_tst_tv_length = octree_size(depth);
    zox_tst_tv_region = spawn_region(world, prefab_region, terrain, 666, int2_zero, int2_one, int2_zero,
        int2_single(length * region_dividor));
    const entity done[] = { zox_id(GenerateMountains), zox_id(GenerateTowns), zox_id(GenerateDungeons), zox_id(GenerateCaves) };
    zox_tst_generate_from(world, zox_tst_tv_region, done, 4);     // from its population on
    const int side = length * zox_tst_tv_side;
    const entity town = spawn_town(world, prefab_town, zox_tst_tv_region, 666, int2_single(side / 2),
        byte2_single(side), 5, 5);
    zox_setv(town, GenerateTown, 0);
    const entity tunk = zox_new();
    zox_set_link(world, tunk, RegionLink, zox_tst_tv_region);
    for (int i = 0; i < zox_tst_tv_chunks; i++) {
        const int3 position = { i % zox_tst_tv_side, 0, i / zox_tst_tv_side };
        const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_terrain, terrain, position, depth);
        zox_remove(chunk, StreamedChunk);  // not generated once initialized: its voxels the test's
        zox_setv(chunk, Seed, position_seed(666, position));
        zox_set_link(world, chunk, TunkLink, tunk);
        zox_tst_tv_chunk[i] = chunk;
    }
}

// once made: their ground, 4 blocks of the realm's first block, and their spawn zones on
static inline void zox_tst_tv_ground(ecs* world) {
    const byte depth = zox_getv(zox_tst_world_terrain, NodeDepth);
    for (int i = 0; i < zox_tst_tv_chunks; i++) {
        const entity chunk = zox_tst_tv_chunk[i];
        VoxelNode* node = zox_getm(chunk, VoxelNode);
        for (int x = 0; x < zox_tst_tv_length; x++) for (int y = 0; y < 4; y++) for (int z = 0; z < zox_tst_tv_length; z++) {
            set_VoxelNode(node, depth, (byte3) { x, y, z }, 1);
        }
        optimize_reduce_VoxelNode(node);    // as generated: its parents hold their most common solid
        zox_setv(chunk, RenderDistance, 0);
        zox_setv(chunk, NpcSpawnZone, 1);
        zox_setv(chunk, NpcSpawnZoneDirty, 0);
    }
}

byte zox_tst_town_villagers_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    zox_tst_tv_frames++;
    zox_tst_progress(zox_tst_tv_stage * 1000 + zox_tst_tv_frames);
    if (zox_tst_tv_stage == 0) {
        zox_tst_tv_spawn(world, terrain);
        zox_tst_tv_stage = 1;
        return 0;
    }
    if (zox_tst_tv_stage == 1) {
        zox_tst_waiting = "the town's chunks made, its population map";
        for (int i = 0; i < zox_tst_tv_chunks; i++) {
            if (zox_has(zox_tst_tv_chunk[i], PreInitialize) || zox_has(zox_tst_tv_chunk[i], FindNeighbors)) {
                return 0;
            }
        }
        if (zox_has(zox_tst_tv_region, Generating)) {
            return 0;
        }
        zox_tst_tv_ground(world);
        zox_tst_tv_stage = 2;
        zox_tst_tv_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the town's chunks to spawn their npcs";
    for (int i = 0; i < zox_tst_tv_chunks; i++) {
        if (!zox_has(zox_tst_tv_chunk[i], CharactersSpawned)) {
            return zox_tst_tv_frames > 600;
        }
    }
    return 1;
}

void zox_tst_town_villagers_check(ecs* world) {
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    const int side = zox_tst_tv_length * zox_tst_tv_side;
    int villagers = 0, npcs = 0, empty = 0;
    for (int i = 0; i < zox_tst_tv_chunks; i++) {
        int here = 0;
        zox_each_link(world, zox_tst_tv_chunk[i], ChunkCharacters, npc) {
            const int3 block = zox_valid(npc) ? real_position_to_block_position(zox_getv(npc, HomePosition), scale) : int3_zero;
            const byte in_town = zox_valid(npc) && block.x >= 0 && block.z >= 0 && block.x < side && block.z < side;
            npcs += zox_valid(npc);
            here += in_town && zox_has(npc, Villager);
        }
        villagers += here;
        empty += !here;
    }
    zox_log("[tst] [metric] town_villagers rate max [%i]: [%i] chunks spawned [%i] npcs, [%i] villagers, [%i] chunks without",
        character_spawn_rate_max, zox_tst_tv_chunks, npcs, villagers, empty);
    zox_tst_check(!empty, "[%i] of [%i] town chunks have no villager", empty, zox_tst_tv_chunks);
    zox_tst_check(villagers >= zox_tst_tv_chunks, "the town has [%i] villagers, its [%i] chunks one each at least",
        villagers, zox_tst_tv_chunks);
}

void zox_tsts_town_villagers(ecs* world) {
    zox_tst_add("town_villagers", zox_tst_town_villagers_ready, zox_tst_town_villagers_check, 120);
    zox_tst_set_setup("town_villagers", NULL, 1);
    zox_tst_add("town_villagers_xr", zox_tst_town_villagers_ready, zox_tst_town_villagers_check, 120);
    zox_tst_set_setup("town_villagers_xr", zox_tst_town_villagers_xr_setup, 1);
}
