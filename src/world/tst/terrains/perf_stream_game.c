// tst: perf_stream_game, streaming as a player plays: walks then flies a set path through generated land (a perf test)
//  - the whole game on a fixed seed (tst.sh seeded_tests, zox_tst_seed), alone at far 8 (tst.sh perf_tests)
//  - once the player spawns and the land settles: a fixed dt (zox_tst_clock), so each run moves the same each frame;
//    walks zox_tst_psg_walk_seconds over the land (terrain_height_at) toward its region's first town and through it,
//    then rises zox_tst_psg_fly_height blocks over it and flies on the same way for zox_tst_psg_fly_seconds
//  - logs: stream steps (a tunk border crossed until the tunk crossed into is at its lod for where the player is)
//    median and p95, chunks spawned a second (wall time), frame ms median, p95 and slowest,
//    frames over 33ms (hitches), and frames spent in a town
//  - run: bash bsh/tst.sh perf_stream_game [--release] [--gpu], bash bsh/tests/perf.sh perf_stream_game
#define zox_tst_psg_dt (1.0 / 60.0)
#define zox_tst_psg_walk_seconds 12.0
#define zox_tst_psg_rise_seconds 2.0
#define zox_tst_psg_fly_seconds 14.0
#define zox_tst_psg_walk_speed 6.0f      // blocks a second
#define zox_tst_psg_fly_speed 24.0f
#define zox_tst_psg_fly_height 24.0f     // blocks over the walk's height
#define zox_tst_psg_steps_max 512
byte zox_tst_psg_stage = 0;
int zox_tst_psg_settled = 0;
zox_tst_clock zox_tst_psg_clock;
zox_tst_frames zox_tst_psg_frames;
float3 zox_tst_psg_origin;
float2 zox_tst_psg_direction;
float zox_tst_psg_offset = 0;   // the character's height over the land's at its spawn
TerrainHeights zox_tst_psg_heights;
int2 zox_tst_psg_stream;
double zox_tst_psg_crossings[zox_tst_psg_steps_max], zox_tst_psg_steps[zox_tst_psg_steps_max];
int2 zox_tst_psg_tunks[zox_tst_psg_steps_max];   // the tunk each crossing went into
byte zox_tst_psg_done[zox_tst_psg_steps_max];
int zox_tst_psg_crossed = 0, zox_tst_psg_caught = 0, zox_tst_psg_stepped = 0;
int zox_tst_psg_spawn_start = 0, zox_tst_psg_town_frames = 0;
double zox_tst_psg_wall_start = 0;

// the way to walk: toward the region's first town (through its middle), else along +x +z
static inline void zox_tst_psg_aim(ecs* world, entity character) {
    const entity region = zox_tst_player_region(world);
    entity towns[zox_children_capacity];
    const uint count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
    const float scale = zox_getv(local_terrain, BlockScale);
    zox_tst_psg_origin = zox_getv(character, Position3D);
    float2 to = { 1, 1 };
    if (count) {
        const int2 town = zox_getv(towns[0], BlockPosition2);
        to = (float2) { town.x * scale - zox_tst_psg_origin.x, town.y * scale - zox_tst_psg_origin.z };
        zox_log("[tst] perf_stream_game: walking to town [%ix%i], [%.0f] blocks away", town.x, town.y,
            sqrtf(to.x * to.x + to.y * to.y) / scale);
    } else {
        zox_log("[tst] perf_stream_game: no town in the player's region, walking along +x +z");
    }
    const float length = sqrtf(to.x * to.x + to.y * to.y);
    zox_tst_psg_direction = length > 0.001f ? (float2) { to.x / length, to.y / length } : (float2) { 0.7071f, 0.7071f };
}

// the land's height at a world position, in world units
static inline float zox_tst_psg_land(float x, float z, float scale) {
    return terrain_height_at(&zox_tst_psg_heights, (int2) { (int) floorf(x / scale), (int) floorf(z / scale) }) * scale;
}

// the path at a time: blocks along it and its height over the land
static inline float3 zox_tst_psg_path(double t, float scale) {
    const double walk = zox_tst_psg_walk_seconds, rise = zox_tst_psg_rise_seconds;
    float along = (float) (t < walk ? t : walk) * zox_tst_psg_walk_speed;
    float over = 0;
    if (t > walk) {
        const float rising = (float) ((t - walk) / rise);
        over = zox_tst_psg_fly_height * (rising < 1 ? rising : 1);
        along += (float) (t - walk) * zox_tst_psg_fly_speed;
    }
    const float x = zox_tst_psg_origin.x + zox_tst_psg_direction.x * along * scale;
    const float z = zox_tst_psg_origin.z + zox_tst_psg_direction.y * along * scale;
    return (float3) { x, zox_tst_psg_land(x, z, scale) + zox_tst_psg_offset + over * scale, z };
}

// a tunk at its lod: there, at its distance from the stream, none of its chunks swapping lod (ChunkLodDirty)
static inline byte zox_tst_psg_tunk_ready(ecs* world, int2 position, int2 stream) {
    const entity tunk = int2_hashmap_get(zox_get(local_terrain, TunkLinks)->value, position);
    if (!zox_valid(tunk) || zox_getv(tunk, RenderDistance) != int2_distance(stream, position)) {
        return 0;
    }
    const Chunk3Stack* stack = zox_get(tunk, Chunk3Stack);
    for (int k = 0; k < stack->length; k++) {
        if (!zox_valid(stack->value[k]) || zox_has(stack->value[k], ChunkLodDirty)) {
            return 0;
        }
    }
    return stack->length > 0;
}

// a stream step: a tunk border crossed until the tunk crossed into is at its lod; unsettled if the next crossing comes first
//  (it moves every near tunk's lod again)
static inline void zox_tst_psg_stream_steps(ecs* world) {
    const entity camera = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CameraLink) : 0;
    if (!zox_valid(camera) || !zox_has(camera, StreamPosition)) {
        return;
    }
    const int3 stream3 = zox_getv(camera, StreamPosition);
    const int2 stream = { stream3.x, stream3.z };
    if (!int2_equals(stream, zox_tst_psg_stream) && zox_tst_psg_crossed < zox_tst_psg_steps_max) {
        zox_tst_psg_tunks[zox_tst_psg_crossed] = stream;
        zox_tst_psg_crossings[zox_tst_psg_crossed++] = zox_current_time;
        zox_tst_psg_stream = stream;
    }
    const int i = zox_tst_psg_crossed - 1;
    if (i >= 0 && !zox_tst_psg_done[i] && zox_tst_psg_tunk_ready(world, zox_tst_psg_tunks[i], stream)) {
        zox_tst_psg_done[i] = 1;
        zox_tst_psg_caught++;
        zox_tst_psg_steps[zox_tst_psg_stepped++] = zox_current_time - zox_tst_psg_crossings[i];
    }
}

// spawned, the land settled round it: the path's start
static inline byte zox_tst_psg_start(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the land round the spawned player to settle";
    const int busy = zox_tst_perf_busy(world);
    zox_tst_progress(-busy);
    zox_tst_psg_settled = busy ? 0 : zox_tst_psg_settled + 1;
    if (zox_tst_psg_settled < 3 || !zox_tst_clock_prepare(&zox_tst_psg_clock, zox_tst_psg_dt)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    if (!terrain_heights_begin(world, local_terrain, &zox_tst_psg_heights)) {
        zox_tst_check(0, "the terrain has no heights");
        return 1;
    }
    zox_tst_psg_aim(world, character);
    const float scale = zox_getv(local_terrain, BlockScale);
    zox_tst_psg_offset = zox_tst_psg_origin.y - zox_tst_psg_land(zox_tst_psg_origin.x, zox_tst_psg_origin.z, scale);
    const int3 stream = zox_getv(zox_get_link(world, dbg_player, CameraLink), StreamPosition);
    zox_tst_psg_stream = (int2) { stream.x, stream.z };
    zox_tst_psg_spawn_start = stream_slots_spawn;
    zox_tst_psg_wall_start = get_time_ms();
    zox_tst_frames_begin(world, &zox_tst_psg_frames);
    zox_tst_psg_stage = 1;
    return 0;
}

byte zox_tst_perf_stream_game_ready(ecs* world) {
    if (!zox_tst_psg_stage) {
        return zox_tst_psg_start(world);
    }
    zox_tst_frames_tick(world, &zox_tst_psg_frames);
    const double begin = get_time_ms();
    zox_tst_psg_stream_steps(world);
    zox_tst_frames_exclude(&zox_tst_psg_frames, get_time_ms() - begin);
    zox_tst_clock_tick(&zox_tst_psg_clock);
    zox_tst_waiting = "walking then flying the path";
    const entity character = zox_tst_player_character(world);
    if (!character || !zox_valid(local_terrain)) {
        zox_tst_check(0, "the player's character or terrain is gone");
        return 1;
    }
    zox_tst_psg_town_frames += zox_has(character, InTown);
    const double t = zox_tst_psg_clock.time;
    if (t >= zox_tst_psg_walk_seconds + zox_tst_psg_fly_seconds) {
        return 1;
    }
    zox_setv(character, Position3D, zox_tst_psg_path(t, zox_getv(local_terrain, BlockScale)));
    zox_setv(character, Velocity3D, float3_zero);
    return 0;
}

// frame times: median, p95, slowest, over 33.3ms
static inline void zox_tst_psg_frames_log(ecs* world) {
    const int count = zox_tst_psg_frames.count;
    double* times = zox_tst_psg_frames.times;
    int hitches = 0;
    for (int i = 0; i < count; i++) {
        hitches += times[i] > 1000.0 / 30;
    }
    const double median = zox_tst_median(times, count);
    zox_tst_perf("frame_ms_median", median, "ms");
    zox_tst_perf("frame_ms_p95", count ? times[count * 95 / 100] : 0, "ms");
    zox_tst_perf("frame_ms_max", count ? times[count - 1] : 0, "ms");
    zox_tst_perf("hitches_over_33ms", hitches, "frames");
}

void zox_tst_perf_stream_game_check(ecs* world) {
    (void) world;
    zox_tst_perf_scale("perf_stream_game");
    zox_tst_clock_check(&zox_tst_psg_clock, "perf_stream_game");
    const double seconds = (get_time_ms() - zox_tst_psg_wall_start) / 1000.0;
    const int chunks = (stream_slots_spawn - zox_tst_psg_spawn_start) * (world_height_default * 2 + 1);
    zox_log("[tst] [metric] perf_stream_game: [%i] frames in [%.1fs], [%i] tunk crossings, [%i] caught up, [%i] chunks "
        "spawned, [%i] frames in a town", zox_tst_psg_frames.count, seconds, zox_tst_psg_crossed, zox_tst_psg_caught,
        chunks, zox_tst_psg_town_frames);
    zox_tst_check(zox_tst_psg_crossed > 0, "no tunk crossings were measured");
    zox_tst_frames_log(world, &zox_tst_psg_frames, "perf_stream_game");
    const int steps = zox_tst_psg_stepped;
    const double step_median = zox_tst_median(zox_tst_psg_steps, steps);
    zox_tst_perf("stream_step_median", step_median, "s");
    zox_tst_perf("stream_step_p95", steps ? zox_tst_psg_steps[steps * 95 / 100] : 0, "s");
    zox_tst_perf("stream_steps_unsettled", zox_tst_psg_crossed - zox_tst_psg_caught, "steps");
    zox_tst_perf("chunks_a_second", seconds > 0 ? chunks / seconds : 0, "chunks");  // more is better
    zox_tst_psg_frames_log(world);
    zox_tst_frames_dispose(&zox_tst_psg_frames);
}
