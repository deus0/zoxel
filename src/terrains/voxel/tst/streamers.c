// tst: two_streamers, the terrain streams round every streamer, not just the last one to move
//  - no player: a realm and terrain of its own (world_only.c), two streamers 20 chunks apart (spawn_streamer, level 1)
//  - both places load at full detail, then the second steps a chunk along z twice, each step streamed and its land
//      loaded before the next: the first's land stays loaded every frame (it would unload if the terrain streamed
//      only round the last streamer to move)
//  - run: bash bsh/tst.sh two_streamers
#define zox_tst_streamers_steps 2
byte zox_tst_streamers_stage = 0;
double zox_tst_streamers_time = 0;
entity zox_tst_streamers[2];
int zox_tst_streamers_first_lost = 0;
byte zox_tst_streamers_step = 0;

// a streamer's stream caught up with it: its stream position its chunk, not dirty, the terrain's queue empty
static inline byte zox_tst_streamer_caught_up(ecs* world, entity terrain, entity streamer) {
    const int3 at = real_position_to_chunk_position(zox_getv(streamer, Position3D),
        octree_size(zox_getv(terrain, NodeDepth)), zox_getv(terrain, BlockScale));
    const int3 stream = zox_getv(streamer, StreamPosition);
    return at.x == stream.x && at.z == stream.z && !zox_tst_stream_dirty(world, streamer) &&
        !zox_get(terrain, TerrainSpawnQueue)->count;
}

// a place's chunk columns within a chunk of it: how many are generated at full detail
static inline int zox_tst_streamers_loaded(ecs* world, entity terrain, float3 position) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int3 center = real_position_to_chunk_position(position, octree_size(depth), zox_getv(terrain, BlockScale));
    int loaded = 0;
    for (int x = -1; x <= 1; x++) for (int z = -1; z <= 1; z++) {
        const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, (int3) { center.x + x, 0, center.z + z });
        loaded += zox_valid(chunk) && zox_has(chunk, NodeDepth) && zox_getv(chunk, NodeDepth) == depth &&
            !zox_has(chunk, Generating);
    }
    return loaded;
}

byte zox_tst_two_streamers_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    const float3 first = zox_tst_streamers_stage ? zox_getv(zox_tst_streamers[0], Position3D) : float3_zero;
    const float3 second = zox_tst_streamers_stage ? zox_getv(zox_tst_streamers[1], Position3D) : float3_zero;
    zox_tst_progress(zox_tst_streamers_stage * 100 + zox_tst_streamers_step * 10 +
        zox_tst_streamers_loaded(world, terrain, first) + zox_tst_streamers_loaded(world, terrain, second));
    if (zox_tst_streamers_stage == 0) {
        for (byte i = 0; i < 2; i++) {
            zox_tst_streamers[i] = spawn_streamer(world, prefab_streamer, terrain, (float3) { (i * 20 + 0.5f) * chunk, chunk * 1.5f, chunk * 0.5f });
            zox_setv(zox_tst_streamers[i], StreamerLevel, stream_level_tunk);
        }
        zox_tst_streamers_stage = 1;
        zox_tst_streamers_time = zox_current_time;
        return 0;
    }
    if (zox_tst_streamers_stage == 1) {
        zox_tst_waiting = "both streamers' land to load";
        if (zox_tst_streamers_loaded(world, terrain, first) < 9 || zox_tst_streamers_loaded(world, terrain, second) < 9) {
            return zox_current_time - zox_tst_streamers_time > 60;
        }
        zox_tst_streamers_stage = 2;
        return 0;
    }
    // the second stepping a chunk at a time, the first's land must stay
    zox_tst_waiting = "the second streamer stepping, the first's land kept";
    zox_tst_streamers_first_lost += zox_tst_streamers_loaded(world, terrain, first) < 9;
    if (!zox_tst_streamer_caught_up(world, terrain, zox_tst_streamers[1]) ||
        zox_tst_streamers_loaded(world, terrain, second) < 9) {
        return 0;
    }
    if (zox_tst_streamers_step == zox_tst_streamers_steps) {
        return 1;
    }
    zox_setv(zox_tst_streamers[1], Position3D, float3_add(second, (float3) { 0, 0, chunk }));
    zox_tst_streamers_step++;
    return 0;
}

void zox_tst_two_streamers_check(ecs* world) {
    const entity terrain = zox_tst_world_terrain;
    zox_tst_check(zox_valid(terrain), "no terrain was made");
    if (!zox_valid(terrain)) {
        return;
    }
    const int first = zox_tst_streamers_loaded(world, terrain, zox_getv(zox_tst_streamers[0], Position3D));
    const int second = zox_tst_streamers_loaded(world, terrain, zox_getv(zox_tst_streamers[1], Position3D));
    zox_log("[tst] [metric] two_streamers loaded at full detail of 9: by the first [%i], by the second [%i]; frames the first's weren't [%i]",
        first, second, zox_tst_streamers_first_lost);
    zox_tst_check(zox_tst_streamers_stage == 2, "the streamers' land never loaded");
    zox_tst_check(zox_tst_streamers_step == zox_tst_streamers_steps, "the second streamer stepped [%i] of [%i] chunks",
        zox_tst_streamers_step, zox_tst_streamers_steps);
    zox_tst_check(second == 9, "only [%i] of 9 columns by the second streamer are loaded", second);
    zox_tst_check(first == 9 && !zox_tst_streamers_first_lost, "the first streamer's land unloaded while the second moved ([%i] of 9, [%i] frames)",
        first, zox_tst_streamers_first_lost);
}

// tst: coop_streamers, local coop: three streamers near each other (2 chunks apart, their land overlapping), each
//  column's lod is its closest streamer's, the middle one moving doesn't fight the others' lods
//  - each streamer set the columns round it to its own distance when it moved, a closer streamer's land dropped
//      lods (and swapped back when that one moved): the lods fought, laggy, in split screen
//  - the middle one steps a chunk on and back 6 times, each step streamed before the next: the outer two's columns
//      keep distance 0 and their lod every frame
//  - settled (the stream queue empty 3 frames): every column within the far lod of a streamer has its closest
//      streamer's distance
//  - run: bash bsh/tst.sh coop_streamers
#define zox_tst_coop_streamers_count 3
#define zox_tst_coop_streamers_apart 2
#define zox_tst_coop_steps 6
byte zox_tst_coop_stage = 0;
double zox_tst_coop_time = 0;
byte zox_tst_coop_step = 0;
byte zox_tst_coop_settled = 0;
entity zox_tst_coop_streamers[zox_tst_coop_streamers_count];
byte zox_tst_coop_lods[zox_tst_coop_streamers_count];
int zox_tst_coop_fights = 0;
int zox_tst_coop_lod_swaps = 0;
int zox_tst_coop_wrong = 0;
int zox_tst_coop_columns = 0;

static inline int2 zox_tst_coop_point(ecs* world, byte i) {
    const int3 p = zox_getv(zox_tst_coop_streamers[i], StreamPosition);
    return (int2) { p.x, p.z };
}

static inline entity zox_tst_coop_tunk(ecs* world, entity terrain, int2 position) {
    const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, position);
    return zox_valid(tunk) && zox_has(tunk, RenderDistance) ? tunk : 0;
}

// the columns round every streamer: how many have a distance other than to their closest streamer
static inline int zox_tst_coop_wrong_distances(ecs* world, entity terrain, int* columns) {
    int wrong = 0;
    *columns = 0;
    const int lod_far = terrain_lod_far;
    for (int x = -lod_far; x <= (zox_tst_coop_streamers_count - 1) * zox_tst_coop_streamers_apart + lod_far; x++)
    for (int z = -lod_far - 2; z <= lod_far + 2; z++) {
        const int2 position = (int2) { x, z };
        int closest = 255;
        for (byte i = 0; i < zox_tst_coop_streamers_count; i++) {
            const int d = int2_distance(zox_tst_coop_point(world, i), position);
            closest = d < closest ? d : closest;
        }
        const entity tunk = closest <= lod_far ? zox_tst_coop_tunk(world, terrain, position) : 0;
        if (!tunk) {
            continue;
        }
        (*columns)++;
        const int distance = zox_getv(tunk, RenderDistance);
        if (distance != closest) {
            if (wrong < 5) {
                zox_log("[tst] column [%ix%i] has distance [%i], its closest streamer is [%i] away", x, z, distance, closest);
            }
            wrong++;
        }
    }
    return wrong;
}

byte zox_tst_coop_streamers_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    const double t = zox_current_time - zox_tst_coop_time;
    zox_tst_progress(zox_tst_coop_stage * 100 + zox_tst_coop_step * 10 + zox_tst_coop_settled);
    if (zox_tst_coop_stage == 0) {
        for (byte i = 0; i < zox_tst_coop_streamers_count; i++) {
            zox_tst_coop_streamers[i] = spawn_streamer(world, prefab_streamer, terrain,
                (float3) { (i * zox_tst_coop_streamers_apart + 0.5f) * chunk, chunk, 0.5f * chunk });
            zox_setv(zox_tst_coop_streamers[i], StreamerLevel, stream_level_tunk);
        }
        zox_tst_coop_stage = 1;
        zox_tst_coop_time = zox_current_time;
        return 0;
    }
    if (zox_tst_coop_stage == 1) {
        zox_tst_waiting = "every streamer's land to load";
        for (byte i = 0; i < zox_tst_coop_streamers_count; i++) {
            if (zox_tst_streamers_loaded(world, terrain, zox_getv(zox_tst_coop_streamers[i], Position3D)) < 9) {
                return t > 60;
            }
        }
        for (byte i = 0; i < zox_tst_coop_streamers_count; i++) {
            const entity tunk = zox_tst_coop_tunk(world, terrain, zox_tst_coop_point(world, i));
            zox_tst_coop_lods[i] = tunk ? zox_getv(tunk, SimulationLod) : 0;
        }
        zox_tst_coop_stage = 2;
        zox_tst_coop_time = zox_current_time;
        return 0;
    }
    if (zox_tst_coop_stage == 2) {
        // the middle one a chunk on, then back, each step once streamed
        zox_tst_waiting = "the middle streamer stepping, the others' lods kept";
        const entity middle = zox_tst_coop_streamers[1];
        for (byte i = 0; i < zox_tst_coop_streamers_count; i += 2) {
            const entity tunk = zox_tst_coop_tunk(world, terrain, zox_tst_coop_point(world, i));
            zox_tst_coop_fights += !tunk || zox_getv(tunk, RenderDistance) != 0;
            zox_tst_coop_lod_swaps += !tunk || zox_getv(tunk, SimulationLod) != zox_tst_coop_lods[i];
        }
        if (!zox_tst_streamer_caught_up(world, terrain, middle)) {
            return 0;
        }
        if (zox_tst_coop_step == zox_tst_coop_steps) {
            zox_tst_coop_stage = 3;
            return 0;
        }
        const float3 position = zox_getv(middle, Position3D);
        zox_tst_coop_step++;
        zox_setv(middle, Position3D, ((float3) { position.x, position.y, (zox_tst_coop_step % 2 ? 1.5f : 0.5f) * chunk }));
        return 0;
    }
    // settled: the queue empty 3 frames
    zox_tst_waiting = "the stream queue to empty";
    zox_tst_coop_settled = zox_get(terrain, TerrainSpawnQueue)->count ? 0 : zox_tst_coop_settled + 1;
    if (zox_tst_coop_settled < 3) {
        return 0;
    }
    zox_tst_coop_wrong = zox_tst_coop_wrong_distances(world, terrain, &zox_tst_coop_columns);
    zox_tst_coop_stage = 4;
    return 1;
}

void zox_tst_coop_streamers_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] coop_streamers: frames an outer streamer's column wasn't at distance 0 [%i], had another lod [%i]; columns [%i], with a wrong distance [%i]",
        zox_tst_coop_fights, zox_tst_coop_lod_swaps, zox_tst_coop_columns, zox_tst_coop_wrong);
    zox_tst_check(zox_tst_coop_stage == 4, "the streamers' land never loaded and settled (stage [%i])", zox_tst_coop_stage);
    zox_tst_check(!zox_tst_coop_fights, "an outer streamer's own column took the middle one's distance [%i] frames", zox_tst_coop_fights);
    zox_tst_check(!zox_tst_coop_lod_swaps, "an outer streamer's own column changed lod [%i] frames", zox_tst_coop_lod_swaps);
    zox_tst_check(zox_tst_coop_columns > 0 && !zox_tst_coop_wrong, "[%i] of [%i] columns don't have their closest streamer's distance",
        zox_tst_coop_wrong, zox_tst_coop_columns);
}

// tst: no_lods, the setting restreams loaded columns at full detail and restores their lods when switched off
byte zox_tst_no_lods_stage = 0;
entity zox_tst_no_lods_streamer = 0;
entity zox_tst_no_lods_tunk = 0;
int2 zox_tst_no_lods_position = { 0 };
byte zox_tst_no_lods_depth = 0;
byte zox_tst_no_lods_distance = 0;
byte zox_tst_no_lods_block_checked = 0;

static byte zox_tst_no_lods_at_depth(ecs* world, byte depth) {
    if (!zox_valid(zox_tst_no_lods_tunk) || zox_getv(zox_tst_no_lods_tunk, SimulationLod) != terrain_depth - depth) {
        return 0;
    }
    const Chunk3Stack* stack = zox_get(zox_tst_no_lods_tunk, Chunk3Stack);
    for (int i = 0; i < stack->length; i++) {
        const entity chunk = stack->value[i];
        if (!zox_valid(chunk) || zox_getv(chunk, RenderDepth) != depth) {
            return 0;
        }
    }
    return 1;
}

byte zox_tst_no_lods_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    zox_tst_progress(zox_tst_no_lods_stage);
    if (zox_tst_no_lods_stage == 0) {
        terrain_lod_near = 1;
        terrain_lod_far = 4;
        zox_tst_no_lods_streamer = spawn_streamer(world, prefab_streamer, terrain, float3_zero);
        zox_setv(zox_tst_no_lods_streamer, StreamerLevel, stream_level_tunk);
        streamer_restream(world, zox_tst_no_lods_streamer);
        zox_tst_no_lods_position = (int2) { terrain_lod_far, 0 };
        zox_tst_no_lods_stage = 1;
        return 0;
    }
    if (!zox_tst_no_lods_tunk) {
        zox_tst_no_lods_tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, zox_tst_no_lods_position);
        if (!zox_valid(zox_tst_no_lods_tunk) || !zox_has(zox_tst_no_lods_tunk, Chunk3Stack)) {
            zox_tst_waiting = "a loaded column at the far distance";
            return 0;
        }
        zox_tst_no_lods_distance = zox_getv(zox_tst_no_lods_tunk, RenderDistance);
        zox_tst_no_lods_depth = camera_distance_to_terrain_render_depth(zox_tst_no_lods_distance);
        zox_tst_check(zox_getv(zox_tst_no_lods_tunk, SimulationLod) == terrain_depth - zox_tst_no_lods_depth,
            "the new column's SimulationLod wasn't its distance's");
        zox_tst_check(zox_tst_no_lods_depth != zox_getv(terrain, NodeDepth),
            "the far column started at full detail, no lod change to test");
    }
    const entity setting = zox_get_child_by_id(world, main_app, zox_id(SettingNoLods));
    zox_tst_check(zox_valid(setting), "the No Lods setting wasn't spawned");
    if (!zox_valid(setting)) {
        return 1;
    }
    if (zox_tst_no_lods_stage == 1) {
        zox_setv(setting, SettingByte, 1);
        zox_add(setting, Dirty);
        zox_add(setting, Refresh);
        zox_tst_no_lods_stage = 2;
        return 0;
    }
    if (zox_tst_no_lods_stage == 2) {
        zox_tst_waiting = "No Lods to refine the loaded column without moving its streamer";
        if (!zox_tst_no_lods_block_checked) {
            zox_tst_no_lods_block_checked = 1;
            zox_tst_check(disable_terrain_lods, "the No Lods setting observer didn't run");
            zox_tst_check(camera_distance_to_block_depth(zox_tst_no_lods_distance) == block_depth,
                "No Lods left block voxes at a lower detail");
        }
        if (!zox_tst_no_lods_at_depth(world, zox_getv(terrain, NodeDepth))) {
            return 0;
        }
        zox_setv(setting, SettingByte, 0);
        zox_add(setting, Dirty);
        zox_add(setting, Refresh);
        zox_tst_no_lods_stage = 3;
        return 0;
    }
    zox_tst_waiting = "turning No Lods off to restore the far column's old lod";
    return zox_tst_no_lods_at_depth(world, zox_tst_no_lods_depth);
}

void zox_tst_no_lods_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_no_lods_stage == 3, "the No Lods toggle stopped at stage [%i]", zox_tst_no_lods_stage);
    zox_tst_check(zox_valid(zox_tst_no_lods_tunk) &&
        zox_getv(zox_tst_no_lods_tunk, RenderDistance) == zox_tst_no_lods_distance,
        "the setting changed the column's distance instead of only its lod");
    zox_tst_check(!disable_terrain_lods && camera_distance_to_block_depth(zox_tst_no_lods_distance) != block_depth,
        "turning No Lods off didn't restore block vox lods");
    zox_log("[tst] [metric] no_lods: column at distance [%i] refined to full detail and returned to depth [%i]",
        zox_tst_no_lods_distance, zox_tst_no_lods_depth);
}

#include "region_lods.c"
#include "render_distance.c"

void zox_tsts_streamers(ecs* world) {
    zox_tst_add("two_streamers", zox_tst_two_streamers_ready, zox_tst_two_streamers_check, 120);
    zox_tst_set_setup("two_streamers", NULL, 1);
    zox_tst_add("coop_streamers", zox_tst_coop_streamers_ready, zox_tst_coop_streamers_check, 150);
    zox_tst_set_setup("coop_streamers", NULL, 1);
    zox_tst_add("region_lods", zox_tst_region_lods_ready, zox_tst_region_lods_check, 60);
    zox_tst_set_setup("region_lods", NULL, 1);
    zox_tst_add("region_stream", zox_tst_region_stream_ready, zox_tst_region_stream_check, 60);
    zox_tst_set_setup("region_stream", NULL, 1);
    zox_tst_add("region_unload", zox_tst_region_unload_ready, NULL, 60);
    zox_tst_set_setup("region_unload", NULL, 1);
    zox_tst_add("no_lods", zox_tst_no_lods_ready, zox_tst_no_lods_check, 90);
    zox_tst_set_setup("no_lods", NULL, 1);
    zox_tst_add("render_distance", zox_tst_render_distance_ready, NULL, 60);
    zox_tst_set_setup("render_distance", NULL, 1);
}
