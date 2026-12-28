// tst: perf_place, a block placed in a chunk just walked into: its frames' times (the bug: placing a block in the next
//  chunk lags)
//  - each round moves the player a chunk along x, waits for streaming to settle, then places a block where it looks
//    (item_place, as a place swing's hit does) twice: the chunk's first edit, then a second in the same chunk
//  - from each place until the terrain settles again: the slowest frame, the slowest frame's systems other than
//    rendering (software rendering's frames hide the rest), their time summed, and the most meshes building at once;
//    each over the settled frames before the place
//  - a place the stream stepped in (the camera crossed a chunk's edge as it settled) is logged, not averaged
//  - then a crossing place: the player moved just past the next chunk's edge, the camera crossing it (a stream step),
//    a block placed as soon as it aims at the ground (the bug: walk into a chunk and place, the block shows late)
//  - each place: how long till the placed chunk's meshes show it (its edit applied, its meshes built and lit), in
//    frames and ms
//  - --profile logs the slow frames' systems, merges, observers and tables made
//  - run: bash bsh/tst.sh perf_place --release (perf tests run by bsh/tests/perf.sh, not the full suite)
static inline entity zox_tst_phit_block_item(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!found && zox_has(e, ItemBlock) && zox_valid(zox_get_link(world, e, BlockLink))) {
                found = e;
            }
        }
    }
    return found;
}

#define zox_tst_pfp_rounds 3
#define zox_tst_pfp_idle_frames 20
#define zox_tst_pfp_max_frames 120
#define zox_tst_pfp_shown_max 15        // frames a place takes to show at most (a chunk's first edit ~7)
byte zox_tst_pfp_stage = 0;
int zox_tst_pfp_round = 0;
int zox_tst_pfp_frames = 0;         // frames in this stage
int zox_tst_pfp_settled = 0;
double zox_tst_pfp_last = 0;        // the last frame's time, ms
double zox_tst_pfp_idle_wall = 0, zox_tst_pfp_idle_work = 0;  // settled frames before placing, summed
int zox_tst_pfp_idle_count = 0;
double zox_tst_pfp_wall = 0, zox_tst_pfp_work = 0, zox_tst_pfp_work_sum = 0;   // this place's
int zox_tst_pfp_meshes = 0;
int zox_tst_pfp_refused = 0;        // places refused, its cell taken
byte zox_tst_pfp_streamed = 0;      // the stream moved while a place settled
int3 zox_tst_pfp_stream;            // where it streamed from at the place
entity zox_tst_pfp_item = 0;
byte zox_tst_pfp_first_edit = 0;    // the chunk wasn't edited before
entity zox_tst_pfp_chunk = 0;      // the chunk placed into
int zox_tst_pfp_shown_frames = 0;   // frames till its meshes show the place, 0 not yet
double zox_tst_pfp_place_time = 0, zox_tst_pfp_shown_ms = 0;
// by place kind (0 a chunk's first edit, 1 its second, 2 a crossing's): summed over rounds
double zox_tst_pfp_sums[3][6];      // wall, work, work summed, meshes, shown frames, shown ms
int zox_tst_pfp_counts[3];
int zox_tst_pfp_crossing_slowest = 0;  // the most frames a crossing's place took to show

// the placed chunk still editing, or a mesh of it building or lighting (zox_tst_chunks_busy's mesh states)
static inline byte zox_tst_pfp_chunk_busy(ecs* world, entity chunk) {
    if (!zox_valid(chunk)) {
        return 0;
    }
    if ((zox_has(chunk, VoxelNodeQueue) && zox_get(chunk, VoxelNodeQueue)->count) || zox_has(chunk, VoxelNodeDirty) ||
        zox_has(chunk, VoxelNodePostDirty) || zox_has(chunk, ChunkUpdate)) {
        return 1;
    }
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, chunk, meshes);
    for (uint k = 0; k < count; k++) {
        const entity mesh = meshes[k];
        if (!zox_has(mesh, ChunkMesh) || zox_has(mesh, BuildDisabled)) {
            continue;
        }
        if (zox_has(mesh, BuildMesh) || zox_has(mesh, MeshDirty) || zox_has(mesh, BuildMeshColors) ||
            zox_has(mesh, MeshColorsDirty) || (zox_has(mesh, GpuMesh) && zox_getv(mesh, MeshFence))) {
            return 1;
        }
    }
    return 0;
}

// the actionbar's slot data of the realm's first block item (given in stage 0)
static inline entity zox_tst_pfp_slot_item(ecs* world, entity actionbar, entity realm_item) {
    entity slots[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity data = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(data) && zox_getp(world, data) == realm_item) {
            return data;
        }
    }
    return 0;
}

// the player moved along x onto dry land, dropped from two blocks over it: dropped by its old height into a lake,
//  its ray started in the water, never aiming at the ground (a run killed at 600s). The nearest dry column a chunk
//  along x and to either side in z (a stream step of one chunk: further, its placed chunk's distance lagged)
static inline void zox_tst_pfp_move(ecs* world, entity character, float x) {
    const entity terrain = local_terrain;
    const float scale = zox_getv(terrain, BlockScale);
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    float3 position = zox_getv(character, Position3D);
    // none dry (a lake's middle): a chunk on, again from there once settled
    const float on = x + length * scale;
    float3 best = { on, zox_tst_flyby_ground(world, terrain, on, position.z, position.y), position.z };
    for (int i = 0; i < length * length * 2; i++) {
        const int dz = (i / length + 1) / 2 * ((i / length) % 2 ? 1 : -1);
        const float3 at = { x + (i % length) * scale, 0, position.z + dz * scale };
        const float ground = zox_tst_flyby_ground(world, terrain, at.x, at.z, position.y);
        if (!terrain_water_at(world, terrain, (float3) { at.x, ground - scale * 0.5f, at.z })) {
            best = (float3) { at.x, ground, at.z };
            break;
        }
    }
    position = (float3) { best.x, best.y + scale * 2, best.z };
    zox_setv(character, Position3D, position);
}

// the player's aim is on terrain in reach: the chunk it places into, 0 if not
static inline entity zox_tst_pfp_aim(ecs* world, entity character) {
    const RaycastVoxelData* ray = raycast_of(world, character);
    if (ray->result != rayhit_terrain || ray->distance > raycast_range_of(world, character) || !zox_valid(ray->chunk_last)) {
        return 0;
    }
    return ray->chunk_last;
}

// this frame's systems but rendering (and the wait on the gpu): the cpu work an edit adds, summed over threads
static inline double zox_tst_pfp_work_ms(ecs* world) {
    double ms = 0;
    for (int i = 0; i < zox_tst_profile_systems_count; i++) {
        const char* name = zox_get_name(zox_tst_profile_systems[i].system);
        if (name && !strstr(name, "render") && !strstr(name, "gpu_end")) {
            ms += zox_tst_profile_systems[i].frame_ms;
        }
    }
    return ms;
}

byte zox_tst_perf_place_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_profile_frame(world);
    const double now = get_time_ms();
    const double wall = zox_tst_pfp_last ? now - zox_tst_pfp_last : 0;
    const double work = zox_tst_pfp_work_ms(world);
    const entity character = zox_tst_player_character(world);
    // the character saved and unloaded (it walked on, never aiming at dry ground): its block item went with it, the
    //  checks fail (no blocks given to place)
    if (!zox_valid(character) || (zox_tst_pfp_item && !zox_valid(zox_tst_pfp_item))) {
        zox_log("[tst] perf_place: the character or its item was unloaded");
        return 1;
    }
    zox_tst_head_camera_pitch(world, get_skeleton(world, character), -1.1f);
    zox_tst_pfp_frames++;
    zox_tst_progress(zox_tst_pfp_round * 1000 + zox_tst_pfp_stage * 100 + zox_tst_pfp_frames % 100);
    // the settle check walks every chunk: the test's time, not the frame's
    const double busy_start = get_time_ms();
    const int busy = zox_tst_perf_busy(world);
    zox_tst_pfp_last = now + (get_time_ms() - busy_start);
    zox_tst_pfp_settled = busy ? 0 : zox_tst_pfp_settled + 1;
    if (zox_tst_pfp_stage == 0) {
        zox_tst_waiting = "blocks given";
        const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
        const entity realm_item = zox_tst_phit_block_item(world, zox_get_link(world, character, RealmLink));
        if (!zox_valid(zox_tst_pfp_item)) {
            if (!zox_valid(realm_item) || !add_item_to_slot_manager(world, actionbar, character, realm_item, 50)) {
                return 1;   // the checks say so
            }
            zox_tst_pfp_item = realm_item;
            return 0;
        }
        zox_tst_pfp_item = zox_tst_pfp_slot_item(world, actionbar, realm_item);
        if (!zox_valid(zox_tst_pfp_item)) {
            return 1;
        }
        zox_tst_pfp_stage = 1;
        zox_tst_pfp_frames = 0;
        return 0;
    }
    if (zox_tst_pfp_stage == 1) {
        // a chunk along x, then streaming settles and the player stands aiming at the ground
        if (zox_tst_pfp_frames == 1) {
            const entity terrain = local_terrain;
            const float scale = zox_getv(terrain, BlockScale);
            const float side = octree_size(zox_getv(terrain, NodeDepth)) * scale;
            zox_tst_pfp_move(world, character, zox_getv(character, Position3D).x + side);
            zox_tst_pfp_settled = 0;
            return 0;
        }
        static char waiting[192];
        snprintf(waiting, sizeof(waiting), "streaming to settle after a step (queued [%i] generating [%i] lods [%i] lighting [%i] editing [%i] meshing [%i]), aimed at the ground",
            zox_tst_perf_queued, zox_tst_perf_generating, zox_tst_perf_swapping, zox_tst_perf_lighting, zox_tst_perf_editing, zox_tst_perf_meshing);
        zox_tst_waiting = waiting;
        // still in a lake (none dry where it looked), it moves on again once settled
        if (zox_tst_pfp_settled >= 3 && !zox_tst_pfp_aim(world, character) && zox_tst_pfp_frames % 30 == 0) {
            zox_tst_pfp_move(world, character, zox_getv(character, Position3D).x);
        }
        if (zox_tst_pfp_settled < 3 || !zox_tst_pfp_aim(world, character)) {
            zox_tst_pfp_idle_wall = zox_tst_pfp_idle_work = 0;
            zox_tst_pfp_idle_count = 0;
            return 0;
        }
        // settled frames, the place frames' baseline
        zox_tst_pfp_idle_wall += wall;
        zox_tst_pfp_idle_work += work;
        zox_tst_pfp_idle_count++;
        if (zox_tst_pfp_idle_count < zox_tst_pfp_idle_frames) {
            return 0;
        }
        zox_tst_pfp_stage = 2;
    }
    if (zox_tst_pfp_stage == 6) {
        // just past the next chunk's edge along x: the camera crosses it, the stream steps
        if (zox_tst_pfp_frames == 1) {
            const entity terrain = local_terrain;
            const float scale = zox_getv(terrain, BlockScale);
            const float side = octree_size(zox_getv(terrain, NodeDepth)) * scale;
            const entity camera = zox_get_link(world, dbg_player, CameraLink);
            const float camera_x = zox_valid(camera) ? zox_getv(camera, Position3D).x : zox_getv(character, Position3D).x;
            zox_tst_pfp_stream = zox_valid(camera) ? zox_getv(camera, StreamPosition) : int3_zero;
            const float past = (floorf(camera_x / side) + 1) * side - camera_x + scale * 0.75f;     // it steps half a block past
            zox_tst_pfp_move(world, character, zox_getv(character, Position3D).x + past);
            return 0;
        }
        zox_tst_waiting = "aimed at the ground after crossing a chunk";
        // landed first: its ray till then was from where it was, a chunk back (placed there, not past the edge)
        const byte grounded = zox_getv(character, Grounded);
        if (zox_tst_pfp_frames < 4 || !grounded || !zox_tst_pfp_aim(world, character)) {
            // landed in a lake (none dry where it looked): on again
            if (grounded && zox_tst_pfp_frames % 30 == 0) {
                zox_tst_pfp_move(world, character, zox_getv(character, Position3D).x);
            }
            return zox_tst_pfp_frames > zox_tst_pfp_max_frames * 2;
        }
        zox_tst_pfp_stage = 7;
    }
    if (zox_tst_pfp_stage == 2 || zox_tst_pfp_stage == 4 || zox_tst_pfp_stage == 7) {
        // places a block where it aims (its swing's hit)
        zox_tst_waiting = "aimed at the ground to place";
        const entity chunk = zox_tst_pfp_aim(world, character);
        if (!chunk) {
            return 0;
        }
        zox_tst_pfp_first_edit = !zox_has(chunk, Edited);
        zox_tst_pfp_chunk = chunk;
        const byte quantity = zox_getv(zox_tst_pfp_item, Quantity);
        item_place(world, zox_tst_pfp_item, character);
        if (zox_getv(zox_tst_pfp_item, Quantity) == quantity) {
            // its cell taken (grass, a flower): on a chunk along
            zox_log("[tst] perf_place: the block wasn't placed (round [%i]), moving on", zox_tst_pfp_round);
            zox_tst_pfp_refused++;
            zox_tst_pfp_stage = 1;
            zox_tst_pfp_frames = 0;
            return zox_tst_pfp_refused >= 10;
        }
        zox_tst_pfp_wall = zox_tst_pfp_work = zox_tst_pfp_work_sum = 0;
        zox_tst_pfp_shown_frames = 0;
        zox_tst_pfp_place_time = get_time_ms();
        zox_tst_pfp_meshes = 0;
        zox_tst_pfp_streamed = 0;
        // a crossing's from before it crossed (stage 6)
        const entity camera = zox_get_link(world, dbg_player, CameraLink);
        if (zox_tst_pfp_stage != 7) {
            zox_tst_pfp_stream = zox_valid(camera) ? zox_getv(camera, StreamPosition) : int3_zero;
        }
        zox_tst_pfp_frames = 0;
        zox_tst_pfp_settled = 0;
        zox_tst_pfp_stage++;
        return 0;
    }
    // stage 3 or 5: the place's frames till it settles
    zox_tst_waiting = "the terrain to settle after a place";
    const double idle_wall = zox_tst_pfp_idle_wall / zox_tst_pfp_idle_count;
    const double idle_work = zox_tst_pfp_idle_work / zox_tst_pfp_idle_count;
    zox_tst_pfp_wall = fmax(zox_tst_pfp_wall, wall);
    zox_tst_pfp_work = fmax(zox_tst_pfp_work, work);
    zox_tst_pfp_work_sum += work - idle_work;
    // a stream step while it settles (the camera crossing a chunk's edge): its work isn't the place's
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    zox_tst_pfp_streamed |= zox_valid(camera) && !int3_equals(zox_getv(camera, StreamPosition), zox_tst_pfp_stream);
    // meshes building their faces again (BuildMesh), not only relit
    const int rebuilding = zox_count_types(BuildMesh);
    zox_tst_pfp_meshes = rebuilding > zox_tst_pfp_meshes ? rebuilding : zox_tst_pfp_meshes;
    // the placed block shown: its chunk's edit applied and its meshes built and lit
    if (!zox_tst_pfp_shown_frames && zox_tst_pfp_frames > 1 && !zox_tst_pfp_chunk_busy(world, zox_tst_pfp_chunk)) {
        zox_tst_pfp_shown_frames = zox_tst_pfp_frames;
        zox_tst_pfp_shown_ms = get_time_ms() - zox_tst_pfp_place_time;
    }
    if (((zox_tst_pfp_settled < 5 || zox_tst_pfp_frames < 10) && zox_tst_pfp_frames < zox_tst_pfp_max_frames) ||
            (!zox_tst_pfp_shown_frames && zox_tst_pfp_frames < zox_tst_pfp_max_frames * 2)) {
        return 0;
    }
    // not shown in time: counted as the frames it waited, at least
    if (!zox_tst_pfp_shown_frames) {
        zox_tst_pfp_shown_frames = zox_tst_pfp_frames;
        zox_tst_pfp_shown_ms = get_time_ms() - zox_tst_pfp_place_time;
        zox_log("[tst] perf_place: the placed block not shown after [%i] frames", zox_tst_pfp_frames);
    }
    const byte kind = zox_tst_pfp_stage == 3 ? 0 : zox_tst_pfp_stage == 5 ? 1 : 2;
    static const char* kinds[3] = { "first", "second", "crossing" };
    zox_log("[tst] [metric] perf_place round [%i] %s place (chunk edited before [%i]): slowest frame [%.2fms] (settled [%.2fms]), its systems but rendering [%.2fms] (settled [%.2fms]), summed over settled [%.2fms], meshes rebuilding faces [%i], frames [%i], shown after [%i] frames [%.1fms], stream step [%i]",
        zox_tst_pfp_round, kinds[kind], !zox_tst_pfp_first_edit, zox_tst_pfp_wall, idle_wall, zox_tst_pfp_work,
        idle_work, zox_tst_pfp_work_sum, zox_tst_pfp_meshes, zox_tst_pfp_frames, zox_tst_pfp_shown_frames,
        zox_tst_pfp_shown_ms, zox_tst_pfp_streamed);
    // counted only as what it is: the first place in a chunk edited before (from another round) isn't a first edit,
    //  and one with a stream step isn't the place's alone (a crossing's is the stream's step with it)
    if (kind == 2 ? zox_tst_pfp_streamed : (zox_tst_pfp_first_edit == !kind && !zox_tst_pfp_streamed)) {
        zox_tst_pfp_sums[kind][0] += zox_tst_pfp_wall - idle_wall;
        zox_tst_pfp_sums[kind][1] += zox_tst_pfp_work - idle_work;
        zox_tst_pfp_sums[kind][2] += zox_tst_pfp_work_sum;
        zox_tst_pfp_sums[kind][3] += zox_tst_pfp_meshes;
        zox_tst_pfp_sums[kind][4] += zox_tst_pfp_shown_frames;
        zox_tst_pfp_sums[kind][5] += zox_tst_pfp_shown_ms;
        zox_tst_pfp_counts[kind]++;
        if (kind == 2 && zox_tst_pfp_shown_frames > zox_tst_pfp_crossing_slowest) {
            zox_tst_pfp_crossing_slowest = zox_tst_pfp_shown_frames;
        }
    }
    if (kind < 2) {
        zox_tst_pfp_stage = kind ? 6 : 4;
        zox_tst_pfp_frames = 0;
        return 0;
    }
    zox_tst_pfp_round++;
    zox_tst_pfp_stage = 1;
    zox_tst_pfp_frames = 0;
    return zox_tst_pfp_round >= zox_tst_pfp_rounds;
}

void zox_tst_perf_place_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_pfp_item), "no blocks given to place");
    zox_tst_check(zox_tst_pfp_round >= zox_tst_pfp_rounds, "placed in [%i] of [%i] rounds", zox_tst_pfp_round, zox_tst_pfp_rounds);
    zox_tst_check(zox_tst_pfp_counts[0] > 0, "no place was a chunk's first edit");
    // each over the settled frames before it: the place's own cost
    zox_tst_check(zox_tst_pfp_counts[2] > 0, "no crossing place stepped the stream");
    // a placed block's mesh first, the stream step's after it: a place shows in a few frames, crossing or not
    zox_tst_check(zox_tst_pfp_crossing_slowest <= zox_tst_pfp_shown_max,
        "a place after crossing a chunk showed after [%i] frames (want at most [%i])", zox_tst_pfp_crossing_slowest,
        zox_tst_pfp_shown_max);
    static const char* names[3][6] = {
        { "first_edit_frame", "first_edit_work", "first_edit_work_total", "first_edit_meshes", "first_edit_shown_frames", "first_edit_shown" },
        { "second_edit_frame", "second_edit_work", "second_edit_work_total", "second_edit_meshes", "second_edit_shown_frames", "second_edit_shown" },
        { "crossing_frame", "crossing_work", "crossing_work_total", "crossing_meshes", "crossing_shown_frames", "crossing_shown" } };
    static const char* units[6] = { "ms", "ms", "ms", "meshes", "frames", "ms" };
    for (byte kind = 0; kind < 3; kind++) {
        const int count = zox_tst_pfp_counts[kind] ? zox_tst_pfp_counts[kind] : 1;
        for (byte m = 0; m < 6; m++) {
            zox_tst_perf(names[kind][m], zox_tst_pfp_sums[kind][m] / count, units[m]);
        }
    }
    zox_tst_profile_log(world, "perf_place");
}

void zox_tsts_perf_place(ecs* world) {
    zox_tst_add("perf_place", zox_tst_perf_place_ready, zox_tst_perf_place_check, 480);
    zox_tst_set_game("perf_place");
    zox_tst_set_perf("perf_place");
}
