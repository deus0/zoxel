// perf_stream's (the game, gam/zoxel/world/tst/terrains/perf.c) state and helpers, and tables_stream
#define zox_tst_perf_steps 2
#define zox_tst_perf_step_max_seconds 20.0    // tables_stream's fixture step limit
int zox_tst_perf_step = -1;     // -1 waiting for the player to spawn
double zox_tst_perf_step_time = 0;
double zox_tst_perf_total = 0;
double zox_tst_perf_slowest = 0;
double zox_tst_perf_fastest = 0;
zox_tst_frames zox_tst_perf_frames;   // every frame from the first step to the last settling
int zox_tst_perf_settled_frames = 0;
int zox_tst_perf_step_tables = 0;      // tables when the step began
int zox_tst_perf_tables_most = 0;      // the most tables one step made
int zox_tst_perf_tables_total = 0;
uintptr_t* zox_tst_perf_tables_before = NULL;  // tables when the step began
int zox_tst_perf_tables_before_count = 0;

int zox_tst_perf_queued = 0;       // tunk updates waiting in the stream queue
uint zox_tst_perf_flood_start = 0, zox_tst_perf_dark_start = 0;  // the lights' steps as stepping began

static inline int zox_tst_stream_queued(ecs* world) {
    return zox_valid(local_terrain) ? (int) zox_get(local_terrain, TerrainSpawnQueue)->count : 0;
}

// a terrain still busy: its stream queue, or its chunks (zox_tst_chunks_busy, lights/tst/chunk3_parent.c)
static inline int zox_tst_terrain_busy(ecs* world, entity terrain) {
    zox_tst_perf_queued = zox_valid(terrain) ? (int) zox_get(terrain, TerrainSpawnQueue)->count : 0;
    return zox_tst_perf_queued + zox_tst_chunks_busy(world, terrain);
}

// the game's terrain busy (perf_stream, perf_idle)
static inline int zox_tst_perf_busy(ecs* world) {
    return zox_tst_terrain_busy(world, local_terrain);
}

// tunks within zox_tst_near_tunks of the streamer not at their lod yet: missing, an old distance, or a chunk mid swap
//  (what the player sees lag: the land round them), doc/features/streaming.md
#define zox_tst_near_tunks 2
int zox_tst_near_missing = 0, zox_tst_near_distance = 0, zox_tst_near_states[5];   // why they're pending
int zox_tst_near_mesh = 0, zox_tst_near_lights = 0, zox_tst_near_mesh_lights = 0, zox_tst_near_blocked = 0;  // swaps waiting on
static inline int zox_tst_near_pending(ecs* world, int2 stream) {
    zox_tst_near_missing = zox_tst_near_distance = 0;
    zox_tst_near_mesh = zox_tst_near_lights = zox_tst_near_mesh_lights = zox_tst_near_blocked = 0;
    memset(zox_tst_near_states, 0, sizeof(zox_tst_near_states));
    if (!zox_valid(local_terrain)) {
        return 0;
    }
    const TunkLinks* tunks = zox_get(local_terrain, TunkLinks);
    int pending = 0;
    for (int x = -zox_tst_near_tunks; x <= zox_tst_near_tunks; x++)
    for (int z = -zox_tst_near_tunks; z <= zox_tst_near_tunks; z++) {
        const int2 position = { stream.x + x, stream.y + z };
        const int distance = int2_distance(stream, position);
        if (distance > zox_tst_near_tunks) {
            continue;
        }
        const entity tunk = int2_hashmap_get(tunks->value, position);
        if (!zox_valid(tunk)) {
            pending++;
            zox_tst_near_missing++;
            continue;
        }
        if (zox_getv(tunk, RenderDistance) != distance) {
            pending++;
            zox_tst_near_distance++;
            continue;
        }
        const Chunk3Stack* stack = zox_get(tunk, Chunk3Stack);
        for (int k = 0; k < stack->length; k++) {
            if (zox_valid(stack->value[k]) && zox_has(stack->value[k], ChunkLodDirty)) {
                pending++;
                const entity chunk = stack->value[k];
                zox_tst_near_states[zox_getv(chunk, ChunkLodDirty) % 5]++;
                const entity material = get_chunk_material(world, chunk, zox_block_material_solid);
                const entity mesh = material ? zox_get_link(world, material, PreparingMesh) : 0;
                if (zox_getv(chunk, ChunkLodDirty) == zox_chunk_lod_dirty_toggle && zox_valid(mesh)) {
                    zox_tst_near_mesh += zox_has(mesh, BuildMesh) || zox_has(mesh, MeshDirty) || !zox_has(mesh, MeshBuilt);
                    zox_tst_near_lights += zox_chunk_lighting_busy(world, chunk);
                    zox_tst_near_mesh_lights += zox_chunk_mesh_lighting_busy(world, mesh);
                    zox_tst_near_blocked += zox_has(chunk, Generating);
                }
                break;
            }
        }
    }
    return pending;
}

// the table families with the most tables (a pair with many targets fragments)
static inline void zox_tst_log_child_tables(ecs* world, const char* name) {
    static char families[256][zox_table_family_length];
    static int counts[256];
    int total = 0;
    const int count = zox_table_families(world, families, counts, 256, &total);
    zox_log("[tst] [metric] %s tables [%i], counted [%i], families [%i]", name, zox_get_tables_count(world), total, count);
    for (int i = 0; i < count && i < 10; i++) {
        zox_log("[tst] [metric] %s family [%i] tables: %s", name, counts[i], families[i]);
    }
}

static inline void zox_tst_log_new_tables(ecs* world, const char* name, int step) {
    if (!zox_tst_perf_tables_before) {
        return;
    }
    static char families[512][zox_table_family_length];
    static int counts[512];
    int total = 0;
    const int count = zox_new_table_families(world, zox_tst_perf_tables_before, zox_tst_perf_tables_before_count,
        families, counts, 512, &total);
    zox_log("[tst] [metric] %s step [%i] made [%i] tables, in [%i] families", name, step, total, count);
    for (int i = 0; i < count && i < 12; i++) {
        const int length = (int) strlen(families[i]);
        zox_log("[tst] [metric] %s new [%i]: %.110s ... %s", name, counts[i], families[i],
            families[i] + (length > 110 ? length - 110 : length));
    }
}

#define zox_tst_tables_per_step_max 64
entity zox_tst_tables_streamer = 0;

void zox_tst_tables_stream_setup() {
    zox_tst_world_setup();
    terrain_lod_far = 1;
    render_distance_y = 1;
}

byte zox_tst_tables_stream_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    if (!zox_valid(zox_tst_tables_streamer)) {
        terrain_lod_far = 1;
        render_distance_y = 1;
        zox_tst_tables_streamer = spawn_streamer(world, prefab_streamer, terrain,
            (float3) { chunk * 0.5f, chunk, chunk * 0.5f });
        zox_setv(zox_tst_tables_streamer, StreamerLevel, stream_level_tunk);
        zox_tst_perf_step = 0;
        zox_tst_perf_step_time = 0;
        zox_tst_perf_settled_frames = 0;
        return 0;
    }
    const int busy = zox_tst_terrain_busy(world, terrain);
    static char waiting[160];
    snprintf(waiting, sizeof(waiting), "a small terrain stream step to settle: queued [%i] generating [%i] meshing [%i] "
        "lods [%i] lighting [%i] editing [%i]", zox_tst_perf_queued, zox_tst_perf_generating, zox_tst_perf_meshing,
        zox_tst_perf_swapping, zox_tst_perf_lighting, zox_tst_perf_editing);
    zox_tst_waiting = waiting;
    zox_tst_progress(zox_tst_perf_step * 100000.0 + busy);
    if (!zox_tst_perf_step_time) {
        zox_tst_perf_settled_frames = busy ? 0 : zox_tst_perf_settled_frames + 1;
        if (zox_tst_perf_settled_frames < 3) {
            return 0;
        }
    } else {
        const double elapsed = zox_current_time - zox_tst_perf_step_time;
        const int3 at = real_position_to_chunk_position(zox_getv(zox_tst_tables_streamer, Position3D),
            octree_size(zox_getv(terrain, NodeDepth)), zox_getv(terrain, BlockScale));
        const int3 stream = zox_getv(zox_tst_tables_streamer, StreamPosition);
        const byte streamed = at.x == stream.x && at.z == stream.z && !zox_tst_stream_dirty(world, zox_tst_tables_streamer);
        zox_tst_perf_settled_frames = busy || !streamed ? 0 : zox_tst_perf_settled_frames + 1;
        if (zox_tst_perf_settled_frames < 3) {
            if (elapsed > zox_tst_perf_step_max_seconds) {
                zox_tst_check(0, "table stream step [%i] didn't settle in [%.0fs], [%i] still busy",
                    zox_tst_perf_step, zox_tst_perf_step_max_seconds, busy);
                return 1;
            }
            return 0;
        }
        const int made = zox_get_tables_count(world) - zox_tst_perf_step_tables;
        zox_log("[tst] [metric] tables_stream step [%i] settled in [%.3fs], tables made [%i]",
            zox_tst_perf_step, elapsed, made);
        if (made > zox_tst_tables_per_step_max) {
            zox_tst_log_new_tables(world, "tables_stream", zox_tst_perf_step);
        }
        zox_tst_perf_tables_most = int_max(zox_tst_perf_tables_most, made);
        zox_tst_perf_tables_total += made;
        zox_tst_perf_step++;
        if (zox_tst_perf_step >= zox_tst_perf_steps) {
            return 1;
        }
    }
    float3 position = zox_getv(zox_tst_tables_streamer, Position3D);
    position.x += chunk;
    zox_setv(zox_tst_tables_streamer, Position3D, position);
    zox_tst_perf_step_time = zox_current_time;
    zox_tst_perf_settled_frames = 0;
    zox_tst_perf_step_tables = zox_get_tables_count(world);
    if (zox_tst_perf_tables_before) {
        free(zox_tst_perf_tables_before);
    }
    zox_tst_perf_tables_before = zox_tables_snapshot(world, &zox_tst_perf_tables_before_count);
    return 0;
}

// tst: tables_stream, streaming across chunks doesn't make many flecs tables
//  - a world of its own and one streamer, no player or game flow; counts the tables each chunk step makes
//  - each new table is merge work and notifies every observer (lag spikes crossing chunks),
//      ChildOf children get tables per parent, so chunks' children must use non fragmenting parents
//  - logs the table families with the most tables (pairs with many targets), to find the next to fix
//  - run: bash bsh/tst.sh tables_stream
// npcs labels, glyphs, stats, skills and items are non fragmenting children now (they made 400 to 2500
//  tables a step as ChildOf children), bones, the combined vox and renderer children too (a town's step made
//  727, 142 now on zox_tst_seed=666), a guard against it getting worse, lower it as more stop fragmenting
//  (doc/children.md). The small fixture's first step makes 45; 64 leaves ordinary headroom and catches the old leak.

void zox_tst_tables_stream_check(ecs* world) {
    zox_tst_perf_scale("tables_stream");
    zox_tst_log_child_tables(world, "tables_stream");
    zox_log("[tst] [metric] tables_stream steps [%i] tables made [%i], most in a step [%i]",
        zox_tst_perf_steps, zox_tst_perf_tables_total, zox_tst_perf_tables_most);
    zox_tst_perf("tables_made", zox_tst_perf_tables_total, "tables");
    zox_tst_check(zox_tst_perf_tables_most <= zox_tst_tables_per_step_max,
        "a chunk step made [%i] tables, over [%i]", zox_tst_perf_tables_most, zox_tst_tables_per_step_max);
}

void zox_tsts_perf(ecs* world) {
    zox_tst_add("tables_stream", zox_tst_tables_stream_ready, zox_tst_tables_stream_check, 200);
    zox_tst_set_setup("tables_stream", zox_tst_tables_stream_setup, 1);
    zox_tst_set_perf("tables_stream");
}
