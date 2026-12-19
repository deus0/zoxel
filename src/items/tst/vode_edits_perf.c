// tst: perf_vode_edits, many block voxes placed and removed, their phases timed over rounds (a perf test)
//  - the all air chunk fixture (air_chunk.c), the fixture's own blocks (vox_blocks.c, no realm content): ground written
//    once, then each round places (multi_block_place, all queued at once) a single on every cell, a wide one on every
//    other x (the last across the +x chunk edge), a tall one on every cell and one on every other z under the chunk,
//    across its -y edge; then removes every base (its fillers go with it)
//  - each phase timed in ms and frames: place (queued to every voxel set), spawn (to every base's block vox linked,
//    chunk_voxel_link), remove (queued to every voxel gone), despawn (to every block vox deleted)
//  - the same layout and seed (zox_tst_seed, else 666) each run, a warmup round, then rounds waiting for the chunks to
//    settle between them; logs each phase's median and spread (slowest - fastest), the links and their bytes, the
//    chunk's octree bytes
//  - run: bash bsh/tst.sh perf_vode_edits [--release], bash bsh/tests/perf.sh perf_vode_edits
// tst: vode_edits_stress, perf_vode_edits' rounds over six chunks at once (a stress test: bash bsh/tst.sh stress)
//  - the layout in each of the air chunk fixture's top chunks with a +x neighbour (4608 block voxes a round), all
//    its 18 chunks settled between rounds
//  - checks every phase finishes, no link left or dangling in any chunk, and no frame past zox_tst_pve_frame_cap
#define zox_tst_pve_warmup 1
#define zox_tst_pve_rounds_max 6
#define zox_tst_pve_max 8192
#define zox_tst_pve_frame_cap 4000.0    // ms, the slowest frame a stress round may take (debug builds)
#define zox_tst_pve_phases 4
byte zox_tst_pve_stage = 0;
int zox_tst_pve_round = 0, zox_tst_pve_frames = 0;
byte zox_tst_pve_stress = 0;    // vode_edits_stress: six chunks' layouts
int zox_tst_pve_rounds = zox_tst_pve_rounds_max;
entity zox_tst_pve_chunks[18];   // the air chunk, its +x and -y neighbours (stress: all 18)
byte zox_tst_pve_chunks_count = 3;
double zox_tst_pve_last = 0, zox_tst_pve_slowest = 0;   // a ready call's time, the slowest frame in rounds
int3 zox_tst_pve_bases[zox_tst_pve_max];
byte zox_tst_pve_kinds[zox_tst_pve_max];
entity zox_tst_pve_vodes[zox_tst_pve_max];
int zox_tst_pve_count = 0;
double zox_tst_pve_begin = 0;
double zox_tst_pve_ms[zox_tst_pve_phases][zox_tst_pve_rounds_max], zox_tst_pve_frame_counts[zox_tst_pve_phases][zox_tst_pve_rounds_max];
const char* zox_tst_pve_names[zox_tst_pve_phases] = { "place", "spawn", "remove", "despawn" };
uint zox_tst_pve_links = 0, zox_tst_pve_bytes = 0, zox_tst_pve_nodes = 0;

static inline void zox_tst_pve_add(int3 base, byte kind) {
    zox_tst_pve_bases[zox_tst_pve_count] = base;
    zox_tst_pve_kinds[zox_tst_pve_count++] = kind;
}

// the bases, in world blocks from the air chunk's corner o: singles at y 2, wide at 5, tall at 9, tall at -1 (its top at 0)
static inline void zox_tst_pve_layout(int3 o, int length) {
    for (int x = 0; x < length; x++)
    for (int z = 0; z < length; z++) {
        zox_tst_pve_add((int3) { o.x + x, o.y + 2, o.z + z }, zox_tst_vox_single);
        if (x % 2) {
            zox_tst_pve_add((int3) { o.x + x, o.y + 5, o.z + z }, zox_tst_vox_wide);
        }
        zox_tst_pve_add((int3) { o.x + x, o.y + 9, o.z + z }, zox_tst_vox_tall);
        if (z % 2 == 0) {
            zox_tst_pve_add((int3) { o.x + x, o.y - 1, o.z + z }, zox_tst_vox_tall);
        }
    }
}

static inline void zox_tst_pve_ground_at(ecs* world, int3 block) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, zox_tst_world_terrain, block, &local);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    set_VoxelNode(zox_getm(chunk, VoxelNode), zox_getv(chunk, NodeDepth), local, zox_tst_vox_ground(world));
    zox_octree_lock_end(lock);
    zox_add(chunk, VoxelNodeDirty);
}

// ground under every base's bottom cells, written once
static inline void zox_tst_pve_ground(ecs* world) {
    for (int i = 0; i < zox_tst_pve_count; i++) {
        const int3 b = zox_tst_pve_bases[i];
        zox_tst_pve_ground_at(world, (int3) { b.x, b.y - 1, b.z });
        if (zox_tst_pve_kinds[i] == zox_tst_vox_wide) {
            zox_tst_pve_ground_at(world, (int3) { b.x + 1, b.y - 1, b.z });
        }
    }
}

static inline byte zox_tst_pve_settled(ecs* world) {
    for (byte c = 0; c < zox_tst_pve_chunks_count; c++) {
        if (zox_tst_vl_busy(world, zox_tst_pve_chunks[c])) {
            return 0;
        }
    }
    return 1;
}

static inline entity zox_tst_pve_vode(ecs* world, int3 block) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, zox_tst_world_terrain, block, &local);
    return chunk ? chunk_voxel_link(world, chunk, local) : 0;
}

// a base's other cell (wide: +x, tall: +y), itself for a single
static inline int3 zox_tst_pve_part(int i) {
    const int3 b = zox_tst_pve_bases[i];
    const byte kind = zox_tst_pve_kinds[i];
    return (int3) { b.x + (kind == zox_tst_vox_wide), b.y + (kind == zox_tst_vox_tall), b.z };
}

// each phase's count of bases done: 0 placed, 1 spawned, 2 removed, 3 despawned
static inline int zox_tst_pve_done(ecs* world, byte phase) {
    const entity terrain = zox_tst_world_terrain;
    int done = 0;
    for (int i = 0; i < zox_tst_pve_count; i++) {
        const int3 b = zox_tst_pve_bases[i];
        if (phase == 0) {
            done += terrain_voxel_at(world, terrain, b) == zox_tst_vox_value(world, zox_tst_pve_kinds[i]) &&
                terrain_voxel_at(world, terrain, zox_tst_pve_part(i)) != 0;
        } else if (phase == 1) {
            done += zox_valid(zox_tst_pve_vode(world, b));
        } else if (phase == 2) {
            done += !terrain_voxel_at(world, terrain, b) && !terrain_voxel_at(world, terrain, zox_tst_pve_part(i));
        } else {
            done += !zox_valid(zox_tst_pve_vodes[i]) && !zox_tst_pve_vode(world, b);
        }
    }
    return done;
}

static inline void zox_tst_pve_place(ecs* world) {
    int placed = 0;
    for (int i = 0; i < zox_tst_pve_count; i++) {
        placed += multi_block_place(world, zox_tst_world_terrain, zox_tst_world_realm, zox_tst_pve_bases[i],
            zox_tst_vox_value(world, zox_tst_pve_kinds[i]), 0, 0);
    }
    zox_tst_check(placed == zox_tst_pve_count, "round [%i] placed [%i] of [%i]", zox_tst_pve_round, placed, zox_tst_pve_count);
}

static inline void zox_tst_pve_remove(ecs* world) {
    for (int i = 0; i < zox_tst_pve_count; i++) {
        zox_tst_pve_vodes[i] = zox_tst_pve_vode(world, zox_tst_pve_bases[i]);
        terrain_queue_voxel(world, zox_tst_world_terrain, zox_tst_pve_bases[i], 0, 0);
    }
}

static inline void zox_tst_pve_memory(ecs* world) {
    uint valid;
    zox_tst_pve_links = zox_tst_pve_bytes = 0;
    for (byte c = 0; c < zox_tst_pve_chunks_count; c++) {
        zox_tst_pve_links += chunk_voxel_links_count(world, zox_tst_pve_chunks[c], &valid);
        zox_tst_pve_bytes += chunk_voxel_links_bytes(world, zox_tst_pve_chunks[c]);
    }
    zox_tst_pve_nodes = count_nodes_VoxelNode(zox_get(zox_tst_pve_chunks[0], VoxelNode));
}

static inline void zox_tst_pve_next(byte stage) {
    zox_tst_pve_stage = stage;
    zox_tst_pve_frames = 0;
    zox_tst_pve_begin = get_time_ms();
}

// a phase waited on (stage 2 to 5): records its time once every base is done, 0 while waiting
static inline byte zox_tst_pve_phase(ecs* world, byte phase) {
    const int done = zox_tst_pve_done(world, phase);
    if (done < zox_tst_pve_count && zox_tst_pve_frames < 600) {
        return 0;
    }
    zox_tst_check(done == zox_tst_pve_count, "round [%i] %s: [%i] of [%i]", zox_tst_pve_round,
        zox_tst_pve_names[phase], done, zox_tst_pve_count);
    const int r = zox_tst_pve_round - zox_tst_pve_warmup;
    if (r >= 0) {
        zox_tst_pve_ms[phase][r] = get_time_ms() - zox_tst_pve_begin;
        zox_tst_pve_frame_counts[phase][r] = zox_tst_pve_frames;
    }
    zox_tst_pve_next(zox_tst_pve_stage + 1);
    return 1;
}

static inline void zox_tst_pve_start(ecs* world, entity air) {
    const entity terrain = zox_tst_world_terrain;
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const int3 a = zox_getv(air, ChunkPosition);
    const ChunkLinks* links = zox_get(terrain, ChunkLinks);
    zox_tst_pve_chunks[0] = air;
    zox_tst_pve_chunks[1] = int3_hashmap_get(links->value, (int3) { a.x + 1, a.y, a.z });
    zox_tst_pve_chunks[2] = int3_hashmap_get(links->value, (int3) { a.x, a.y - 1, a.z });
    zox_tst_pve_count = 0;
    zox_tst_pve_layout((int3) { a.x * length, a.y * length, a.z * length }, length);
    if (zox_tst_pve_stress) {
        zox_tst_pve_chunks_count = 1 + zox_tst_air_neighbors_count;
        memcpy(zox_tst_pve_chunks + 1, zox_tst_air_neighbors, sizeof(entity) * zox_tst_air_neighbors_count);
        for (int x = -1; x <= 0; x++) for (int z = -1; z <= 1; z++) {
            if (x || z) {
                zox_tst_pve_layout((int3) { (a.x + x) * length, a.y * length, (a.z + z) * length }, length);
            }
        }
    }
    zox_tst_pve_ground(world);
}

// stress: the slowest frame while rounds run
static inline void zox_tst_pve_frame_time(void) {
    const double now = get_time_ms();
    if (zox_tst_pve_last && zox_tst_pve_round >= zox_tst_pve_warmup && zox_tst_pve_stage > 1) {
        zox_tst_pve_slowest = now - zox_tst_pve_last > zox_tst_pve_slowest ? now - zox_tst_pve_last : zox_tst_pve_slowest;
    }
    zox_tst_pve_last = now;
}

// no link left, none dangling (each to a valid block vox)
static inline void zox_tst_pve_links_left(ecs* world) {
    uint valid, count, left = 0, dangling = 0;
    for (byte c = 0; c < zox_tst_pve_chunks_count; c++) {
        count = chunk_voxel_links_count(world, zox_tst_pve_chunks[c], &valid);
        left += count;
        dangling += count - valid;
    }
    zox_tst_check(!left && !dangling, "round [%i]: [%u] links left, [%u] dangling", zox_tst_pve_round, left, dangling);
}

byte zox_tst_perf_vode_edits_ready(ecs* world) {
    const entity air = zox_tst_pve_stage ? zox_tst_pve_chunks[0] : zox_tst_air_chunk(world);
    if (!air) {
        return 0;
    }
    zox_tst_pve_frames++;
    zox_tst_pve_frame_time();
    zox_tst_progress(zox_tst_pve_round * 1000 + zox_tst_pve_stage * 100 + zox_tst_pve_frames);
    if (zox_tst_pve_stage == 0) {
        zox_tst_waiting = "the ground layers";
        zox_tst_pve_start(world, air);
        zox_tst_pve_next(1);
        return 0;
    }
    if (zox_tst_pve_stage == 1) {
        zox_tst_waiting = "the chunks settled, a round's blocks placed";
        if (zox_tst_pve_frames < 10 || !zox_tst_pve_settled(world)) {
            return 0;
        }
        zox_tst_pve_place(world);
        zox_tst_pve_next(2);
        return 0;
    }
    if (zox_tst_pve_stage == 2) {
        zox_tst_waiting = "every block placed";
        zox_tst_pve_phase(world, 0);
    }
    if (zox_tst_pve_stage == 3) {
        zox_tst_waiting = "every block's block vox spawned";
        if (!zox_tst_pve_phase(world, 1)) {
            return 0;
        }
        zox_tst_pve_memory(world);
        zox_tst_pve_remove(world);
        zox_tst_pve_next(4);
        return 0;
    }
    if (zox_tst_pve_stage == 4) {
        zox_tst_waiting = "every block removed";
        zox_tst_pve_phase(world, 2);
    }
    if (zox_tst_pve_stage == 5) {
        zox_tst_waiting = "every block vox deleted";
        zox_tst_pve_phase(world, 3);
    }
    if (zox_tst_pve_stage < 6) {
        return 0;
    }
    zox_tst_pve_links_left(world);
    if (++zox_tst_pve_round < zox_tst_pve_warmup + zox_tst_pve_rounds) {
        zox_tst_pve_next(1);
        return 0;
    }
    zox_tst_pve_stage = 7;
    return 1;
}

void zox_tst_perf_vode_edits_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_pve_stage == 7, "it stopped at round [%i] stage [%i]", zox_tst_pve_round, zox_tst_pve_stage);
    zox_log("[tst] [metric] perf_vode_edits: [%i] block voxes a round, [%i] rounds after [%i] warmup", zox_tst_pve_count,
        zox_tst_pve_rounds, zox_tst_pve_warmup);
    char what[64];
    for (byte p = 0; p < zox_tst_pve_phases; p++) {
        snprintf(what, sizeof(what), "%s_ms", zox_tst_pve_names[p]);
        zox_tst_perf_rounds(what, zox_tst_pve_ms[p], zox_tst_pve_rounds, "ms");
        snprintf(what, sizeof(what), "%s_frames", zox_tst_pve_names[p]);
        zox_tst_perf_rounds(what, zox_tst_pve_frame_counts[p], zox_tst_pve_rounds, "frames");
    }
    zox_tst_perf("links", zox_tst_pve_links, "links");
    zox_tst_perf("links_bytes", zox_tst_pve_bytes, "bytes");
    zox_tst_perf("octree_bytes", zox_tst_pve_nodes * sizeof(VoxelNode), "bytes");
    zox_tst_perf("slowest_frame_ms", zox_tst_pve_slowest, "ms");
    if (zox_tst_pve_stress) {
        zox_tst_check(zox_tst_pve_slowest <= zox_tst_pve_frame_cap, "a frame took [%.0f]ms, over the cap [%.0f]ms",
            zox_tst_pve_slowest, zox_tst_pve_frame_cap);
    }
}

void zox_tst_vode_edits_stress_setup() {
    zox_tst_pve_stress = 1;
    zox_tst_pve_rounds = 3;
}

void zox_tsts_perf_vode_edits(ecs* world) {
    zox_tst_add("perf_vode_edits", zox_tst_perf_vode_edits_ready, zox_tst_perf_vode_edits_check, 600);
    zox_tst_set_setup("perf_vode_edits", NULL, 1);
    zox_tst_set_perf("perf_vode_edits");
    zox_tst_add("vode_edits_stress", zox_tst_perf_vode_edits_ready, zox_tst_perf_vode_edits_check, 600);
    zox_tst_set_setup("vode_edits_stress", zox_tst_vode_edits_stress_setup, 1);
    zox_tst_set_stress("vode_edits_stress");
}
