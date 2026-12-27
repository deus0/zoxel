// tst: perf_stream, measures streaming as the player moves across chunks, and the world's size
//  - after the player spawns, moves its character one chunk at a time in a straight line
//  - times each step until the terrain settles: streaming moved to the new chunk, and no chunks
//      are generating, building sides or meshes
//  - logs [tst] [metric] lines (step times, flecs tables, and the frames while stepping: frames.c's summary) to
//      compare runs, i.e. when optimizing
//      (software rendering in tests, so compare runs on the same machine)
//  - profiles every frame while stepping: the slowest frames and the systems making them (lag spikes)
//  - waits for each step to settle; the runner's no-progress watchdog catches a stuck stream, not a slow machine
//  - run: bash bsh/tst.sh perf_stream
// perf_stream_edge: the same test with this byte on, each step walks the character a chunk along x then back to
//  where it spawned, over the same edge (the streamer keeps its chunk past the edge, doc/todo/next.md)
byte zox_tst_perf_edge = 0;
byte zox_tst_perf_stream_ready(ecs* world) {
    if (zox_tst_perf_step == -1) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_log("[tst] [metric] perf_stream spawn_tables [%i]", zox_get_tables_count(world));
        zox_log("[tst] [metric] perf_stream lights on spawning: flood steps [%u] dark steps [%u] emitter sides lit [%u]",
            light_flood_steps, light_dark_steps, light_emitter_queued);
        zox_tst_perf_flood_start = light_flood_steps;
        zox_tst_perf_dark_start = light_dark_steps;
        zox_tst_perf_step = 0;
        zox_tst_perf_step_time = 0;
    }
    zox_tst_profile_frame(world);
    if (zox_tst_perf_step_time) {
        zox_tst_frames_tick(world, &zox_tst_perf_frames);
    }
    zox_tst_waiting = "streaming to settle after a step";
    // the walk over every chunk is the test's time, not the game's: left out of the frame times
    const double busy_start = get_time_ms();
    const int busy = zox_tst_perf_busy(world);
    zox_tst_frames_exclude(&zox_tst_perf_frames, get_time_ms() - busy_start);
    zox_tst_progress(zox_tst_perf_step * 100000.0 + busy);
    // the first load settles before the first step, so each step counts only its own work and tables
    if (!zox_tst_perf_step_time) {
        zox_tst_perf_settled_frames = busy ? 0 : zox_tst_perf_settled_frames + 1;
        if (zox_tst_perf_settled_frames < 3) {
            return 0;
        }
    }
    if (zox_tst_perf_step_time) {
        const double elapsed = zox_current_time - zox_tst_perf_step_time;
        // streaming noticed the move: the camera streams from the chunk it's in
        byte streamed = 0;
        const entity camera = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CameraLink) : 0;
        if (zox_valid(camera) && zox_has(camera, StreamPosition) && zox_valid(local_terrain)) {
            const float scale = zox_getv(local_terrain, BlockScale);
            const int length = octree_size(zox_getv(local_terrain, NodeDepth));
            const int3 camera_chunk = real_position_to_chunk_position(zox_getv(camera, Position3D), length, scale);
            const int3 stream = zox_getv(camera, StreamPosition);
            streamed = camera_chunk.x == stream.x && camera_chunk.z == stream.z && !zox_tst_stream_dirty(world, camera);
        }
        // settled for a few frames in a row
        zox_tst_perf_settled_frames = busy || !streamed ? 0 : zox_tst_perf_settled_frames + 1;
        if (zox_tst_perf_settled_frames < 3) {
            return 0;
        }
        const int tables_made = zox_get_tables_count(world) - zox_tst_perf_step_tables;
        zox_log("[tst] [metric] perf_stream step [%i] settled in [%.3fs], tables made [%i]", zox_tst_perf_step, elapsed, tables_made);
        zox_tst_perf_tables_most = tables_made > zox_tst_perf_tables_most ? tables_made : zox_tst_perf_tables_most;
        zox_tst_perf_tables_total += tables_made;
        // what the step made, by family (the last step's, and any step making a lot)
        if (zox_tst_perf_step == zox_tst_perf_steps - 1 || tables_made > 200) {
            zox_tst_log_new_tables(world, "perf_stream", zox_tst_perf_step);
        }
        zox_tst_perf_total += elapsed;
        if (elapsed > zox_tst_perf_slowest) {
            zox_tst_perf_slowest = elapsed;
        }
        if (!zox_tst_perf_fastest || elapsed < zox_tst_perf_fastest) {
            zox_tst_perf_fastest = elapsed;
        }
        zox_tst_perf_step++;
        if (zox_tst_perf_step >= zox_tst_perf_steps) {
            char label[128];
            zox_tst_frames_label(label, sizeof(label));
            zox_log("[tst] [metric] perf_stream %s: steps [%i] settle in seconds average [%.3f] fastest [%.3f] slowest [%.3f]",
                label, zox_tst_perf_steps, zox_tst_perf_total / zox_tst_perf_steps, zox_tst_perf_fastest, zox_tst_perf_slowest);
            zox_log("[tst] [metric] perf_stream steps [%i] average [%.3fs] slowest [%.3fs] tables [%i]",
                zox_tst_perf_steps, zox_tst_perf_total / zox_tst_perf_steps, zox_tst_perf_slowest, zox_get_tables_count(world));
            zox_tst_perf("step_average", zox_tst_perf_total / zox_tst_perf_steps, "s");
            zox_tst_perf("step_slowest", zox_tst_perf_slowest, "s");
            zox_tst_frames_log(world, &zox_tst_perf_frames, "perf_stream");
            zox_tst_frames_dispose(&zox_tst_perf_frames);
            zox_tst_profile_log(world, "perf_stream");
            // lighting's share, to weigh splitting sky and block light (doc/features/day_night.md): its systems' time,
            //  its flood and dark steps; --noemitters runs it without glow stones and lamps
            zox_tst_profile_log_matching(world, "perf_stream", "light");
            zox_log("[tst] [metric] perf_stream lights stepping: flood steps [%u] dark steps [%u] emitters [%s], emitter sides lit since boot [%u]",
                light_flood_steps - zox_tst_perf_flood_start, light_dark_steps - zox_tst_perf_dark_start, zox_no_emitters ? "off" : "on",
                light_emitter_queued);
            return 1;
        }
    }
    // moves the character one chunk along x
    const entity character = zox_tst_player_character(world);
    const entity terrain = local_terrain;
    if (!character || !zox_valid(terrain)) {
        zox_tst_check(0, "the player's character or terrain is gone");
        return 1;
    }
    const float scale = zox_getv(terrain, BlockScale);
    const float chunk_length = octree_size(zox_getv(terrain, NodeDepth)) * scale;
    float3 position = zox_getv(character, Position3D);
    if (zox_tst_perf_edge) {
        // from where it spawned, so frame time doesn't change the path: even steps a chunk along x, odd steps back
        static float3 origin;
        static byte has_origin = 0;
        if (!has_origin) {
            origin = zox_getv(character, Position3D);
            has_origin = 1;
        }
        position.x = origin.x + (zox_tst_perf_step % 2 ? 0 : chunk_length);
    } else {
        position.x += chunk_length;
    }
    position.y += scale * 2;
    zox_setv(character, Position3D, position);
    if (!zox_tst_perf_step_time) {
        zox_tst_frames_begin(world, &zox_tst_perf_frames);
    }
    zox_tst_perf_step_time = zox_current_time;
    zox_tst_perf_settled_frames = 0;
    zox_tst_perf_step_tables = zox_get_tables_count(world);
    if (zox_tst_perf_tables_before) {
        free(zox_tst_perf_tables_before);
    }
    zox_tst_perf_tables_before = zox_tables_snapshot(world, &zox_tst_perf_tables_before_count);
    return 0;
}

void zox_tst_perf_stream_check(ecs* world) {
    zox_tst_perf_scale("perf_stream");
    zox_tst_log_child_tables(world, "perf_stream");
}

// perf_stream_edge's setup: turns the edge byte on, its steps walk back over the same edge
void zox_tst_perf_edge_setup() {
    zox_tst_perf_edge = 1;
}

// tst: perf_fly, the player flies across the terrain like playing, not stepping and waiting like perf_stream
//  - diagonal (two chunk borders at once), about a chunk a second, for zox_tst_fly_seconds, streaming never
//    settles, so its spikes stack like they do in play
//  - profiles every frame, the slowest frames and systems, run in release at default settings for real numbers:
//      bash bsh/build.sh zoxel --release, then the release binary with --tst perf_fly --profile --nosaves
//  - run: bash bsh/tst.sh perf_fly --stress (tests default to --tiny terrain)
// 2s: just past the first chunk crossing (worst case 1/0.7071 = 1.42s), which is all the check needs
#define zox_tst_fly_seconds 2.0
#define zox_tst_fly_chunks_per_second 1.0
double zox_tst_fly_start = 0;
float zox_tst_fly_height = 0;
// near lod latency: from crossing into a tunk until the tunks near the player are at their lod (zox_tst_near_pending)
double zox_tst_fly_crossed = 0;     // the oldest crossing not caught up with, 0 once caught up
byte zox_tst_fly_streaming = 0;
int2 zox_tst_fly_stream;
int zox_tst_fly_crossings = 0, zox_tst_fly_caught = 0;
double zox_tst_fly_latency_total = 0, zox_tst_fly_latency_most = 0;

// once a second: the queue and its slots by kind; each crossing: how long the land near the player lags
static inline void zox_tst_fly_stream_metrics(ecs* world) {
    const entity camera = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CameraLink) : 0;
    if (!zox_valid(camera) || !zox_has(camera, StreamPosition)) {
        return;
    }
    const int3 stream3 = zox_getv(camera, StreamPosition);
    const int2 stream = { stream3.x, stream3.z };
    if (!zox_tst_fly_streaming) {
        zox_tst_fly_streaming = 1;
        zox_tst_fly_stream = stream;
    } else if (stream.x != zox_tst_fly_stream.x || stream.y != zox_tst_fly_stream.y) {
        zox_tst_fly_stream = stream;
        zox_tst_fly_crossings++;
        if (!zox_tst_fly_crossed) {
            zox_tst_fly_crossed = zox_current_time;
        }
    }
    const int pending = zox_tst_near_pending(world, stream);
    if (zox_tst_fly_crossed && !pending) {
        const double latency = zox_current_time - zox_tst_fly_crossed;
        zox_tst_fly_latency_total += latency;
        zox_tst_fly_latency_most = latency > zox_tst_fly_latency_most ? latency : zox_tst_fly_latency_most;
        zox_tst_fly_caught++;
        zox_tst_fly_crossed = 0;
    }
    static double logged = 0;
    static int lod = 0, distance = 0, spawn = 0;
    if (zox_current_time - logged >= 1.0) {
        logged = zox_current_time;
        zox_log("[tst] [metric] perf_fly queue [%i] slots lod [%i] distance [%i] spawn [%i] near pending [%i] (missing [%i] distance [%i] swaps generating [%i] spawning [%i] toggling [%i]: mesh [%i] lights [%i] mesh lights [%i] generating or sides [%i])",
            zox_tst_stream_queued(world), stream_slots_lod - lod, stream_slots_distance - distance, stream_slots_spawn - spawn, pending,
            zox_tst_near_missing, zox_tst_near_distance, zox_tst_near_states[1] + zox_tst_near_states[2], zox_tst_near_states[3], zox_tst_near_states[4],
            zox_tst_near_mesh, zox_tst_near_lights, zox_tst_near_mesh_lights, zox_tst_near_blocked);
        lod = stream_slots_lod;
        distance = stream_slots_distance;
        spawn = stream_slots_spawn;
    }
}

byte zox_tst_perf_fly_ready(ecs* world) {
    if (!zox_tst_fly_start) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_fly_start = zox_current_time;
        const entity character = zox_tst_player_character(world);
        zox_tst_fly_height = zox_getv(character, Position3D).y + 8 * zox_getv(local_terrain, BlockScale);
    }
    zox_tst_profile_frame(world);
    zox_tst_fly_stream_metrics(world);
    const double elapsed = zox_current_time - zox_tst_fly_start;
    // characters alive (the player and npcs: InsideBlock, set on every character), once a second (counting walks
    //  every table)
    static int characters_peak = 0;
    static double characters_counted = 0;
    if (zox_current_time - characters_counted >= 1.0) {
        characters_counted = zox_current_time;
        const int characters = zox_count_types(InsideBlock);
        if (characters > characters_peak) {
            characters_peak = characters;
        }
    }
    if (elapsed >= zox_tst_fly_seconds) {
        zox_log("[tst] [metric] perf_fly characters peak [%i]", characters_peak);
    }
    zox_tst_waiting = "flying across the terrain";
    zox_tst_progress(elapsed);
    if (elapsed >= zox_tst_fly_seconds) {
        return 1;
    }
    const entity character = zox_tst_player_character(world);
    if (!character || !zox_valid(local_terrain)) {
        zox_tst_check(0, "the player's character or terrain is gone");
        return 1;
    }
    const float scale = zox_getv(local_terrain, BlockScale);
    const float chunk_length = octree_size(zox_getv(local_terrain, NodeDepth)) * scale;
    const float distance = elapsed * zox_tst_fly_chunks_per_second * chunk_length * 0.7071f;
    // from where it spawned, so frame time doesn't change the path
    static float3 origin;
    static byte has_origin = 0;
    if (!has_origin) {
        origin = zox_getv(character, Position3D);
        has_origin = 1;
    }
    const float3 position = { origin.x + distance, zox_tst_fly_height, origin.z + distance };
    zox_setv(character, Position3D, position);
    zox_setv(character, Velocity3D, float3_zero);
    return 0;
}

void zox_tst_perf_fly_check(ecs* world) {
    zox_tst_perf_scale("perf_fly");
    zox_tst_check(zox_tst_fly_crossings > 0, "no chunk crossings were measured");
    // the number to lower: how long the land round the player lags behind a crossing
    zox_log("[tst] [metric] perf_fly near lod latency: crossings [%i] caught up [%i] average [%.2fs] most [%.2fs] behind at the end [%.2fs]",
        zox_tst_fly_crossings, zox_tst_fly_caught, zox_tst_fly_caught ? zox_tst_fly_latency_total / zox_tst_fly_caught : 0,
        zox_tst_fly_latency_most, zox_tst_fly_crossed ? zox_current_time - zox_tst_fly_crossed : 0);
    zox_tst_perf("near_lod_latency", zox_tst_fly_caught ? zox_tst_fly_latency_total / zox_tst_fly_caught : 0, "s");
    zox_tst_perf("near_lod_latency_most", zox_tst_fly_latency_most, "s");
    zox_tst_perf("near_lod_behind_at_end", zox_tst_fly_crossed ? zox_current_time - zox_tst_fly_crossed : 0, "s");
    zox_tst_profile_log(world, "perf_fly");
}
