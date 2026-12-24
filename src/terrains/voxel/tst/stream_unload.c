// tst: stream_unload, land the stream leaves is unloaded a little a frame, and kept if it comes back first
//  (src/terrains/voxel/sys/stream_unload.c)
//  - a world of its own, a streamer at the origin; once loaded, unloading is paused (zox_stream_unload_chunks 0)
//  - kept: the streamer steps a chunk along x, columns behind it are left (TunkUnloading); it steps back before they're
//      unloaded: a left column is the same tunk again, untagged
//  - the same with unloading on, back 1 to 4 frames after, one of them as the columns are left: none are lost
//  - a little a frame: unloading on, the streamer jumps far away: every old column is tagged, they go over frames,
//      no frame deleting more than zox_stream_unload_chunks and a column's stack, till none are left
//  - run: bash bsh/tst.sh stream_unload
byte zox_tst_unload_stage = 0;
entity zox_tst_unload_streamer = 0;
entity zox_tst_unload_tunk = 0;     // a column left, then come back to
int2 zox_tst_unload_tunk_position;
int zox_tst_unload_settled = 0;
int zox_tst_unload_frames = 0;
int zox_tst_unload_unloaded = 0;      // chunks gone so far: real progress, not frames
int zox_tst_unload_chunks_last = 0;
int zox_tst_unload_most = 0;        // the most chunks one frame deleted
int zox_tst_unload_stack = 0;
int zox_tst_unload_wait = 1;        // frames away, then back

void zox_tst_stream_unload_setup() {
    zox_tst_world_setup();
    terrain_lod_far = 1;
    render_distance_y = 1;
}

static inline entity zox_tst_unload_tunk_at(ecs* world, entity terrain, int2 position) {
    return int2_hashmap_get(zox_get(terrain, TunkLinks)->value, position);
}

// a column tagged TunkUnloading, 0 if none
static inline entity zox_tst_unload_find(ecs* world) {
    entity found = 0;
    zox_each_begin(TunkPosition);
        if (!found && zox_has(e, TunkUnloading)) {
            found = e;
        }
    zox_each_end();
    return found;
}

static inline byte zox_tst_unload_settle(ecs* world, entity terrain) {
    const entity streamer = zox_tst_unload_streamer;
    const int3 position = real_position_to_chunk_position(zox_getv(streamer, Position3D),
        octree_size(zox_getv(terrain, NodeDepth)), zox_getv(terrain, BlockScale));
    const byte swept = int3_equals(position, zox_getv(streamer, StreamSwept)) && zox_getv(streamer, StreamRow) < 0;
    zox_tst_unload_settled = !swept || zox_tst_terrain_busy(world, terrain) ? 0 : zox_tst_unload_settled + 1;
    return zox_tst_unload_settled >= 3;
}

byte zox_tst_stream_unload_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const float chunk = octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale);
    const int far_distance = terrain_lod_far;
    zox_tst_progress(zox_tst_unload_stage * 1000 + zox_tst_unload_wait * 100 + zox_tst_unload_unloaded);
    zox_tst_unload_frames++;
    if (zox_tst_unload_stage == 0) {
        zox_tst_unload_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { chunk * 0.5f, chunk * 1.5f, chunk * 0.5f });
        zox_setv(zox_tst_unload_streamer, StreamerLevel, stream_level_tunk);
        zox_tst_unload_stage = 1;
        return 0;
    }
    if (zox_tst_unload_stage == 1) {
        zox_tst_waiting = "the land to load";
        if (!zox_tst_unload_settle(world, terrain)) {
            return 0;
        }
        // paused, and a step along x: columns behind it are left
        zox_stream_unload_chunks = 0;
        float3 position = zox_getv(zox_tst_unload_streamer, Position3D);
        position.x += chunk;
        zox_setv(zox_tst_unload_streamer, Position3D, position);
        zox_tst_unload_stage = 2;
        zox_tst_unload_frames = 0;
        return 0;
    }
    if (zox_tst_unload_stage == 2) {
        zox_tst_waiting = "a column left (TunkUnloading)";
        zox_tst_unload_tunk = zox_tst_unload_find(world);
        if (!zox_tst_unload_tunk) {
            if (zox_tst_unload_frames > 600) {
                zox_tst_check(0, "no column was tagged TunkUnloading after the streamer stepped away");
                return 1;
            }
            return 0;
        }
        zox_tst_unload_tunk_position = zox_getv(zox_tst_unload_tunk, TunkPosition);
        zox_tst_unload_stack = zox_get(zox_tst_unload_tunk, Chunk3Stack)->length;
        // back before it's unloaded
        float3 position = zox_getv(zox_tst_unload_streamer, Position3D);
        position.x -= chunk;
        zox_setv(zox_tst_unload_streamer, Position3D, position);
        zox_tst_unload_stage = 3;
        zox_tst_unload_settled = 0;
        zox_tst_unload_frames = 0;
        return 0;
    }
    if (zox_tst_unload_stage == 3) {
        zox_tst_waiting = "the streamer back, the column kept";
        if (!zox_tst_unload_settle(world, terrain)) {
            return 0;
        }
        const entity tunk = zox_tst_unload_tunk_at(world, terrain, zox_tst_unload_tunk_position);
        zox_tst_check(tunk == zox_tst_unload_tunk, "the column the streamer came back to was made again, not kept");
        zox_tst_check(zox_valid(tunk) && !zox_has(tunk, TunkUnloading), "the column it came back to is still unloading");
        // on again, a step away
        zox_stream_unload_chunks = 64;
        float3 position = zox_getv(zox_tst_unload_streamer, Position3D);
        position.x += chunk;
        zox_setv(zox_tst_unload_streamer, Position3D, position);
        zox_tst_unload_stage = 5;
        zox_tst_unload_frames = 0;
        return 0;
    }
    if (zox_tst_unload_stage == 5) {
        zox_tst_waiting = "a step away again";
        if (zox_tst_unload_frames < zox_tst_unload_wait) {
            return 0;
        }
        float3 position = zox_getv(zox_tst_unload_streamer, Position3D);
        position.x -= chunk;
        zox_setv(zox_tst_unload_streamer, Position3D, position);
        zox_tst_unload_stage = 6;
        zox_tst_unload_settled = 0;
        zox_tst_unload_frames = 0;
        return 0;
    }
    if (zox_tst_unload_stage == 6) {
        zox_tst_waiting = "back from a step away";
        if (!zox_tst_unload_settle(world, terrain) || zox_tst_unload_frames < 10) {
            return 0;
        }
        int missing = 0;
        for (int x = -far_distance; x <= far_distance; x++) {
            missing += !zox_valid(zox_tst_unload_tunk_at(world, terrain, (int2) { x, 0 })) + !zox_valid(zox_tst_unload_tunk_at(world, terrain, (int2) { 0, x }));
        }
        zox_tst_check(!missing, "back after [%i] frames, [%i] columns never came back", zox_tst_unload_wait, missing);
        if (!missing && zox_tst_unload_wait < 4) {
            zox_tst_unload_wait++;
            float3 position = zox_getv(zox_tst_unload_streamer, Position3D);
            position.x += chunk;
            zox_setv(zox_tst_unload_streamer, Position3D, position);
            zox_tst_unload_stage = 5;
            zox_tst_unload_frames = 0;
            return 0;
        }
        zox_tst_unload_tunk = zox_tst_unload_tunk_at(world, terrain, zox_tst_unload_tunk_position);
        // far away: every old column goes, a little a frame
        float3 position = zox_getv(zox_tst_unload_streamer, Position3D);
        position.x += chunk * (far_distance * 2 + 4);
        zox_setv(zox_tst_unload_streamer, Position3D, position);
        zox_tst_unload_chunks_last = zox_count_types(Chunk3);
        zox_tst_unload_stage = 4;
        zox_tst_unload_frames = 0;
        return 0;
    }
    // chunks deleted this frame: those gone (the new place's spawning adds some, it can only hide deletes)
    zox_tst_waiting = "the old land unloaded";
    const int chunks = zox_count_types(Chunk3);
    const int gone = zox_tst_unload_chunks_last - chunks;
    zox_tst_unload_most = gone > zox_tst_unload_most ? gone : zox_tst_unload_most;
    zox_tst_unload_chunks_last = chunks;
    if (gone > 0) {   // progress only on real deletes, spawns can hide them
    zox_tst_unload_unloaded += gone;
}
    const int unloading = zox_count_types(TunkUnloading);
    if (unloading || zox_valid(zox_tst_unload_tunk)) {
        return zox_tst_unload_frames > 1200;
    }
    return 1;
}

void zox_tst_stream_unload_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_count_types(TunkUnloading), "[%i] columns still unloading", zox_count_types(TunkUnloading));
    zox_tst_check(!zox_valid(zox_tst_unload_tunk), "the old column survived after the streamer moved away");
    zox_tst_check(zox_tst_unload_most <= 64 + zox_tst_unload_stack, "a frame deleted [%i] chunks, over [%i] and a stack [%i]",
        zox_tst_unload_most, 64, zox_tst_unload_stack);
    zox_log("[tst] stream_unload: the most chunks one frame deleted [%i] (budget [64], a stack [%i]), took [%i] frames",
        zox_tst_unload_most, zox_tst_unload_stack, zox_tst_unload_frames);
    zox_stream_unload_chunks = 64;
}

// tst: terrain_delete, a realm deleted while its first chunks are still spawning leaves no terrain work behind
//  - no player or game flow: a small world, one streamer, deletion on the first busy spawning frame
//  - run: bash bsh/tst.sh terrain_delete
byte zox_tst_tdelete_stage = 0;
int zox_tst_tdelete_frames = 0;
int zox_tst_tdelete_spawned = 0;
int zox_tst_tdelete_minimum = 0;
int zox_tst_tdelete_rounds = 0;
entity zox_tst_tdelete_realm = 0;
entity zox_tst_tdelete_terrain = 0;
entity zox_tst_tdelete_chunk = 0;

void zox_tst_terrain_delete_setup() {
    zox_tst_renderer_setup();
    zox_tst_world_setup();
    terrain_lod_far = 1;
    render_distance_y = 1;
}

void zox_tst_terrain_delete_large_setup() {
    zox_tst_world_setup();
    terrain_lod_far = 32;
    render_distance_y = 3;
    zox_tst_tdelete_minimum = 512;
}

byte zox_tst_terrain_delete_ready(ecs* world) {
    zox_tst_progress(zox_tst_tdelete_stage == 1 ? zox_tst_tdelete_spawned :
        zox_tst_tdelete_stage * 1000 + zox_tst_tdelete_frames);
    if (zox_tst_tdelete_stage == 0) {
        const entity terrain = zox_tst_world_ready(world);
        if (!terrain) {
            return 0;
        }
        const entity streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { 0.5f, 0.5f, 0.5f });
        zox_setv(streamer, StreamerLevel, stream_level_tunk);
        zox_tst_tdelete_rounds++;
        zox_tst_tdelete_realm = zox_tst_world_realm;
        zox_tst_tdelete_terrain = terrain;
        zox_tst_tdelete_stage = 1;
        return 0;
    }
    if (zox_tst_tdelete_stage == 1) {
        zox_tst_waiting = "chunks actively spawning";
        zox_tst_tdelete_spawned = 0;
        zox_each_begin(TerrainChunk);
            if (!zox_is_prefab(e)) {
                zox_tst_tdelete_spawned++;
                if (!zox_tst_tdelete_chunk) {
                    zox_tst_tdelete_chunk = e;
                }
            }
        zox_each_end();
        if (zox_tst_tdelete_spawned < zox_tst_tdelete_minimum || !zox_tst_tdelete_spawned ||
            !zox_tst_terrain_busy(world, zox_tst_tdelete_terrain)) {
            return 0;
        }
        zox_delete(zox_tst_tdelete_realm);
        zox_tst_tdelete_stage = 2;
        zox_tst_tdelete_frames = 0;
        return 0;
    }
    // the realm, terrain and every chunk gone, a 120 frame cap for the check to say what outlived it
    zox_tst_waiting = "the deleted terrain's work to drain";
    int chunks = 0;
    zox_each_begin(TerrainChunk);
        chunks += !zox_is_prefab(e);
    zox_each_end();
    if ((zox_valid(zox_tst_tdelete_realm) || zox_valid(zox_tst_tdelete_terrain) || zox_valid(zox_tst_tdelete_chunk) || chunks) &&
        ++zox_tst_tdelete_frames < 120) {
        return 0;
    }
    if (zox_tst_tdelete_rounds < 3) {
        zox_tst_world_realm = 0;
        zox_tst_world_terrain = 0;
        zox_tst_tdelete_realm = 0;
        zox_tst_tdelete_terrain = 0;
        zox_tst_tdelete_chunk = 0;
        zox_tst_tdelete_spawned = 0;
        zox_tst_tdelete_stage = 0;
        zox_tst_tdelete_frames = 0;
        return 0;
    }
    return 1;
}

void zox_tst_terrain_delete_check(ecs* world) {
    (void) world;
    zox_log("[tst] terrain_delete: [%i] cycles, the last deleted while [%i] chunks were spawning",
        zox_tst_tdelete_rounds, zox_tst_tdelete_spawned);
    zox_tst_check(!zox_valid(zox_tst_tdelete_realm), "the deleted realm is still alive");
    zox_tst_check(!zox_valid(zox_tst_tdelete_terrain), "the deleted terrain is still alive");
    zox_tst_check(!zox_valid(zox_tst_tdelete_chunk), "a chunk outlived the deleted terrain");
}

void zox_tsts_stream_unload(ecs* world) {
    (void) world;
    zox_tst_add("stream_unload", zox_tst_stream_unload_ready, zox_tst_stream_unload_check, 120);
    zox_tst_set_setup("stream_unload", zox_tst_stream_unload_setup, 1);
    zox_tst_add("terrain_delete", zox_tst_terrain_delete_ready, zox_tst_terrain_delete_check, 60);
    zox_tst_set_setup("terrain_delete", zox_tst_terrain_delete_setup, 1);
    zox_tst_add("terrain_delete_large", zox_tst_terrain_delete_ready, zox_tst_terrain_delete_check, 120);
    zox_tst_set_setup("terrain_delete_large", zox_tst_terrain_delete_large_setup, 1);
    zox_tst_set_game("terrain_delete_large");   // explicit far-32 stress soak, not an ordinary tiny-terrain shard
}
