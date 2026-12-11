/*
 * +------------------------------------------------------+
 * | Zox Module: Voxel Terrain                            |
 * |                                                      |
 * |  Generation - Chunks - Biomes - Heightmaps - State   |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - colored vox models
 *      - todo: don't generate mesh until render is enabled!
 *      - todo: use ChunkOriginDistance instead of RenderDepth for camera distance for TerrainChunks
  *      - todo: delay BlockVoxSpawnSystem to main thread pipeline like character spawning, use same trigger? rest on load? make a resetsystem 2 for this - just  make reset defines use the pipeline
 *
 * */
byte zox_terrain_chunk_lod_system = 0;
// the stream queue's budget a frame (lod changes and spawns, distance only updates are outside it), doc/features/streaming.md
float stream_update_ms = 2;
byte stream_updates_max_per_frame = 8;
// rebuild a chunk's neighbours as its lod starts changing with atomic swaps too (stream.c): to compare
byte zox_terrain_lod_start_rebuild = 0;
byte zox_terrain_no_chunks = 0;   // tunks stream without chunks: their maps only (towns/dbg/maps_dump.c)
float stream_update_aging = 1;  // tunks closer an update counts for each second it waited, so far ones aren't starved
// slots the queue spent, by kind (tests log them: perf_fly), doc/features/streaming.md
int stream_slots_lod = 0, stream_slots_distance = 0, stream_slots_spawn = 0;
// Initial core
#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
// Core
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "eve/_.c"
#include "dbg/_.c"
#include "sys/_.c"
#include "collisions/_.c"
#include "gravity/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

#ifdef zox_tests
// the test level (games/tst/level.c): flat land, one chunk far
void zox_tst_level_terrain() {
    zox_flatlands = 1;
    if (terrain_size_tiny || !zox_settings_is_from_args("Far RD")) {
        terrain_lod_far = 1;
    }
    if (terrain_size_tiny || !zox_settings_is_from_args("Vertical RD")) {
        render_distance_y = 1;
    }
    zox_terrain_size_set_by_args();
}
#endif

static void process_launch_voxel_terrains(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "voxel_terrains"), argv)) {
            process_arguments_terrain(world, argv, 3);
        }
    }
}

void import_voxel_terrains(ecs* world) {
    zox_module(voxel_terrains);
    zox_components_terrain(world);
    zox_systems_terrain(world);
#ifdef zox_tests
    zox_tsts_terrain(world);
    // zox_tst_lod_start_rebuild=1: the neighbours' rebuild as a lod starts changing (stream.c), to compare against
    const char* lod_start = getenv("zox_tst_lod_start_rebuild");
    if (lod_start && (lod_start[0] == '0' || lod_start[0] == '1')) {
        zox_terrain_lod_start_rebuild = lod_start[0] == '1';
    }
#endif
    static const char* launch_args[] = { "--gpu_meshing", "--greedy_meshing", "--no_greedy_meshing", "--vox_gpu_meshing",
        "--vox_cpu_meshing", "--cpu_meshing", "--flatlands", "--tiny", "--medium", "--near", "--far", "--vertical", "--large" };
    spawn_launch_args(world, zox_lookup(world, "voxel_terrains"), launch_args, 13);
    zox_on_add(process_launch_voxel_terrains, [none] args.ArgInvoke);
    spawn_prefabs_terrain(world);
    zox_events_terrain(world);
    zox_add_module(terrain_collisions);
    zox_add_module(gravities);
#ifdef zox_tests
    zox_tst_add_level(zox_tst_level_terrain);
#endif
}
