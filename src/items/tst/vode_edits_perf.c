// tst: perf_vode_edits, many block voxes placed and removed in one chunk, rounds timed (a perf test)
//  - the all air chunk fixture (air_chunk.c): ground layers written at y 0, 3 and 7, then each round places a flower on
//    every cell at y 1, a bed (2 x 1) on every other x at y 4 and a door (1 x 2) on every cell at y 8, all queued
//    at once (multi_block_place); waits till each base's block vox is found (chunk_voxel_link); then removes every
//    base (the beds' and doors' fillers go with them) and waits till no voxel or link is left
//  - logs a round's place (to spawned) and remove (to gone) in ms and frames, the links and their bytes, the chunk's
//    octree nodes; the edits' lookups are the links' (in the octree, or a table)
//  - run: bash bsh/tst.sh perf_vode_edits [--release]
#define zox_tst_pve_rounds 4
byte zox_tst_pve_stage = 0;
int zox_tst_pve_round = 0, zox_tst_pve_frames = 0;
entity zox_tst_pve_chunk = 0;
byte zox_tst_pve_values[3];   // flower, bed, door
double zox_tst_pve_begin = 0;
double zox_tst_pve_place_ms = 0, zox_tst_pve_remove_ms = 0;
int zox_tst_pve_place_frames = 0, zox_tst_pve_remove_frames = 0;
uint zox_tst_pve_links = 0, zox_tst_pve_bytes = 0, zox_tst_pve_nodes = 0;

static inline int zox_tst_pve_length(ecs* world) {
    return octree_size(zox_getv(zox_tst_pve_chunk, NodeDepth));
}

static inline int3 zox_tst_pve_block(ecs* world, int x, int y, int z) {
    const int length = zox_tst_pve_length(world);
    const int3 c = zox_getv(zox_tst_pve_chunk, ChunkPosition);
    return (int3) { c.x * length + x, c.y * length + y, c.z * length + z };
}

// the bases a round places: kind 0 flowers, 1 beds, 2 doors; each calls fn
static inline uint zox_tst_pve_each(ecs* world, byte (*fn)(ecs*, byte, int3)) {
    const int length = zox_tst_pve_length(world);
    uint count = 0;
    for (int x = 0; x < length; x++)
    for (int z = 0; z < length; z++) {
        count += fn(world, 0, zox_tst_pve_block(world, x, 1, z));
        count += x % 2 ? 0 : fn(world, 1, zox_tst_pve_block(world, x, 4, z));
        count += fn(world, 2, zox_tst_pve_block(world, x, 8, z));
    }
    return count;
}

static inline byte zox_tst_pve_place(ecs* world, byte kind, int3 block) {
    return multi_block_place(world, zox_tst_world_terrain, zox_tst_world_realm, block, zox_tst_pve_values[kind], 0, 0);
}

static inline byte zox_tst_pve_remove(ecs* world, byte kind, int3 block) {
    (void) kind;
    return terrain_queue_voxel(world, zox_tst_world_terrain, block, 0, 0);
}

static inline byte zox_tst_pve_spawned(ecs* world, byte kind, int3 block) {
    (void) kind;
    byte3 local;
    const entity chunk = terrain_chunk_local(world, zox_tst_world_terrain, block, &local);
    return chunk && zox_valid(chunk_voxel_link(world, chunk, local));
}

static inline byte zox_tst_pve_left(ecs* world, byte kind, int3 block) {
    const entity terrain = zox_tst_world_terrain;
    const int3 part = kind == 1 ? (int3) { block.x + 1, block.y, block.z } : (int3) { block.x, block.y + 1, block.z };
    return terrain_voxel_at(world, terrain, block) != 0 || zox_tst_pve_spawned(world, kind, block) ||
        (kind && terrain_voxel_at(world, terrain, part) != 0);
}

static inline void zox_tst_pve_ground(ecs* world) {
    const int length = zox_tst_pve_length(world);
    const byte ground = zox_tst_ground_voxel(world, zox_tst_world_realm);
    spinlock* lock = zox_octree_lock(world, zox_tst_pve_chunk);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(zox_tst_pve_chunk, VoxelNode);
    const byte depth = zox_getv(zox_tst_pve_chunk, NodeDepth);
    for (int x = 0; x < length; x++)
    for (int z = 0; z < length; z++) {
        set_VoxelNode(voxels, depth, (byte3) { x, 0, z }, ground);
        set_VoxelNode(voxels, depth, (byte3) { x, 3, z }, ground);
        set_VoxelNode(voxels, depth, (byte3) { x, 7, z }, ground);
    }
    zox_octree_lock_end(lock);
    zox_add(zox_tst_pve_chunk, VoxelNodeDirty);
}

static inline byte zox_tst_pve_setup(ecs* world) {
    const entity realm = zox_tst_world_realm;
    const entity tags[3] = { zox_id(BlockFlower), zox_id(BlockBed), zox_id(BlockDoor) };
    for (byte i = 0; i < 3; i++) {
        const entity block = zox_tst_fplace_block(world, realm, tags[i]);
        zox_tst_check(zox_valid(block), "the realm has no block [%i]", i);
        if (!zox_valid(block)) {
            return 0;
        }
        zox_tst_pve_values[i] = zox_getv(block, BlockIndex);
    }
    zox_tst_pve_ground(world);
    return 1;
}

static inline void zox_tst_pve_memory(ecs* world) {
    uint valid;
    zox_tst_pve_links = chunk_voxel_links_count(world, zox_tst_pve_chunk, &valid);
    zox_tst_pve_bytes = chunk_voxel_links_bytes(world, zox_tst_pve_chunk);
    zox_tst_pve_nodes = count_nodes_VoxelNode(zox_get(zox_tst_pve_chunk, VoxelNode));
}

static inline void zox_tst_pve_next(byte stage) {
    zox_tst_pve_stage = stage;
    zox_tst_pve_frames = 0;
    zox_tst_pve_begin = get_time_ms();
}

byte zox_tst_perf_vode_edits_ready(ecs* world) {
    const entity air = zox_tst_pve_stage ? zox_tst_pve_chunk : zox_tst_air_chunk(world);
    if (!air) {
        return 0;
    }
    zox_tst_pve_chunk = air;
    zox_tst_pve_frames++;
    zox_tst_progress(zox_tst_pve_round * 1000 + zox_tst_pve_stage * 100 + zox_tst_pve_frames);
    const uint expected = zox_tst_pve_length(world) * zox_tst_pve_length(world) * 5 / 2;
    if (zox_tst_pve_stage == 0) {
        zox_tst_waiting = "the ground layers";
        if (!zox_tst_pve_setup(world)) {
            return 1;
        }
        zox_tst_pve_stage = 1;
        return 0;
    }
    if (zox_tst_pve_stage == 1) {
        zox_tst_waiting = "the ground settled, a round's blocks placed";
        if (zox_tst_pve_frames < 20 || zox_has(air, VoxelNodeDirty)) {
            return 0;
        }
        const uint placed = zox_tst_pve_each(world, zox_tst_pve_place);
        zox_tst_check(placed == expected, "round [%i] placed [%u] of [%u]", zox_tst_pve_round, placed, expected);
        zox_tst_pve_next(2);
        return 0;
    }
    if (zox_tst_pve_stage == 2) {
        zox_tst_waiting = "every block's block vox spawned";
        const uint spawned = zox_tst_pve_each(world, zox_tst_pve_spawned);
        if (spawned < expected && zox_tst_pve_frames < 600) {
            return 0;
        }
        zox_tst_check(spawned == expected, "round [%i]: [%u] of [%u] block voxes spawned", zox_tst_pve_round, spawned, expected);
        zox_tst_pve_place_ms += get_time_ms() - zox_tst_pve_begin;
        zox_tst_pve_place_frames += zox_tst_pve_frames;
        zox_tst_pve_memory(world);
        zox_tst_pve_each(world, zox_tst_pve_remove);
        zox_tst_pve_next(3);
        return 0;
    }
    zox_tst_waiting = "every block and block vox removed";
    const uint left = zox_tst_pve_each(world, zox_tst_pve_left);
    if (left && zox_tst_pve_frames < 600) {
        return 0;
    }
    zox_tst_check(!left, "round [%i]: [%u] blocks or block voxes left", zox_tst_pve_round, left);
    zox_tst_pve_remove_ms += get_time_ms() - zox_tst_pve_begin;
    zox_tst_pve_remove_frames += zox_tst_pve_frames;
    uint valid;
    zox_tst_check(!chunk_voxel_links_count(world, air, &valid), "round [%i]: links left", zox_tst_pve_round);
    if (++zox_tst_pve_round < zox_tst_pve_rounds) {
        zox_tst_pve_next(1);
        return 0;
    }
    zox_tst_pve_stage = 4;
    return 1;
}

void zox_tst_perf_vode_edits_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pve_stage == 4, "it stopped at round [%i] stage [%i]", zox_tst_pve_round, zox_tst_pve_stage);
    const float rounds = zox_tst_pve_rounds;
    zox_log("[tst] perf_vode_edits: [%u] block voxes a round, [%i] rounds", zox_tst_pve_links, zox_tst_pve_rounds);
    zox_tst_perf("place ms a round", zox_tst_pve_place_ms / rounds, "ms");
    zox_tst_perf("place frames a round", zox_tst_pve_place_frames / rounds, "frames");
    zox_tst_perf("remove ms a round", zox_tst_pve_remove_ms / rounds, "ms");
    zox_tst_perf("remove frames a round", zox_tst_pve_remove_frames / rounds, "frames");
    zox_tst_perf("links", zox_tst_pve_links, "links");
    zox_tst_perf("links bytes", zox_tst_pve_bytes, "bytes");
    zox_tst_perf("octree bytes", zox_tst_pve_nodes * sizeof(VoxelNode), "bytes");
}

void zox_tsts_perf_vode_edits(ecs* world) {
    zox_tst_add("perf_vode_edits", zox_tst_perf_vode_edits_ready, zox_tst_perf_vode_edits_check, 600);
    zox_tst_set_setup("perf_vode_edits", NULL, 1);
    zox_tst_set_perf("perf_vode_edits");
}
