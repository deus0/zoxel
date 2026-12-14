// tst: vode_links_stream, a bed and a door across chunk edges in streamed land, the streamer leaves and comes back
//  - a world of its own (world_only.c) and a streamer; the bed's base and filler either side of an x chunk edge, the
//    door's base and top either side of a y edge where there's air (else within a chunk, logged)
//  - the streamer goes far (their chunks unloaded, their block voxes gone with them) and back (loaded from their saves)
//  - then the same state checks as vode_links_unload (vode_links.c): parts, lookups, no dangling links; and removing
//    the bed's filler takes its base and block vox
//  - run: bash bsh/tst.sh vode_links_stream
byte zox_tst_vls_stage = 0;
int zox_tst_vls_frames = 0;
int zox_tst_vls_settled = 0;
entity zox_tst_vls_streamer = 0;

void zox_tst_vode_links_stream_setup() {
    zox_tst_world_setup();
    terrain_lod_far = 1;
    render_distance_y = 1;
}

static inline byte zox_tst_vls_settle(ecs* world, entity terrain) {
    const int3 position = real_position_to_chunk_position(zox_getv(zox_tst_vls_streamer, Position3D),
        octree_size(zox_getv(terrain, NodeDepth)), zox_getv(terrain, BlockScale));
    const byte swept = int3_equals(position, zox_getv(zox_tst_vls_streamer, StreamSwept)) &&
        zox_getv(zox_tst_vls_streamer, StreamRow) < 0;
    zox_tst_vls_settled = !swept || zox_tst_terrain_busy(world, terrain) ? 0 : zox_tst_vls_settled + 1;
    return zox_tst_vls_settled >= 3;
}

static inline byte zox_tst_vls_air(ecs* world, int3 a, int3 b) {
    const entity terrain = zox_tst_world_terrain;
    const int3 under = { a.x, a.y - 1, a.z };
    return !terrain_voxel_at(world, terrain, a) && !terrain_voxel_at(world, terrain, b) &&
        terrain_voxel_at(world, terrain, under) >= 0;
}

static inline void zox_tst_vls_add_chunk(int3 block, int length) {
    const int3 c = { (int) floorf(block.x / (float) length), (int) floorf(block.y / (float) length),
        (int) floorf(block.z / (float) length) };
    for (byte i = 0; i < zox_tst_vl_chunks; i++) {
        if (int3_equals(zox_tst_vl_chunk_at[i], c)) {
            return;
        }
    }
    zox_tst_vl_chunk_at[zox_tst_vl_chunks++] = c;
}

// the bed across the x edge at x 0, the door across a y edge if there's air, the highest air found
static inline byte zox_tst_vls_find(ecs* world, int length) {
    byte found = 0;
    for (int y = length * 2 - 2; y > -length && !found; y--) {
        zox_tst_vl_base[0] = (int3) { -1, y, 8 };
        zox_tst_vl_filler[0] = (int3) { 0, y, 8 };
        found = zox_tst_vls_air(world, zox_tst_vl_base[0], zox_tst_vl_filler[0]);
    }
    byte edge = 0;
    for (int c = 1; c >= -1 && !edge; c--) {
        zox_tst_vl_base[1] = (int3) { 3, c * length - 1, 8 };
        zox_tst_vl_filler[1] = (int3) { 3, c * length, 8 };
        edge = zox_tst_vls_air(world, zox_tst_vl_base[1], zox_tst_vl_filler[1]);
    }
    if (!edge) {
        zox_tst_vl_base[1] = (int3) { 3, zox_tst_vl_base[0].y, 8 };
        zox_tst_vl_filler[1] = (int3) { 3, zox_tst_vl_base[0].y + 1, 8 };
        zox_log("[tst] no air across a y chunk edge, the door is within a chunk");
    }
    zox_tst_vl_chunks = 0;
    for (byte i = 0; i < zox_tst_vl_parts; i++) {
        zox_tst_vls_add_chunk(zox_tst_vl_base[i], length);
        zox_tst_vls_add_chunk(zox_tst_vl_filler[i], length);
    }
    return found;
}

static inline byte zox_tst_vls_place(ecs* world) {
    const entity terrain = zox_tst_world_terrain, realm = zox_tst_world_realm;
    const entity tags[zox_tst_vl_parts] = { zox_id(BlockBed), zox_id(BlockDoor) };
    for (byte i = 0; i < zox_tst_vl_parts; i++) {
        const entity block = zox_tst_fplace_block(world, realm, tags[i]);
        zox_tst_vl_value[i] = zox_getv(block, BlockIndex);
        zox_tst_vl_filler_value[i] = block_filler_voxel(world, realm, block);
        zox_tst_check(zox_tst_place_supported(world, terrain, realm, zox_tst_vl_base[i], zox_tst_vl_value[i], 0),
            "the %s wasn't placed", i ? "door" : "bed");
    }
    return 1;
}

static inline byte zox_tst_vls_unloaded(ecs* world) {
    for (byte c = 0; c < zox_tst_vl_chunks; c++) {
        if (zox_valid(zox_tst_vl_chunk(world, c))) {
            return 0;
        }
    }
    return !zox_valid(zox_tst_vl_vode[0]) && !zox_valid(zox_tst_vl_vode[1]);
}

static inline void zox_tst_vls_checks(ecs* world) {
    zox_tst_vl_part_ok(world, 0, 1);
    zox_tst_vl_part_ok(world, 1, 1);
    zox_tst_vl_links_ok(world, 1);
}

static inline void zox_tst_vls_move(ecs* world, float x) {
    float3 position = zox_getv(zox_tst_vls_streamer, Position3D);
    position.x += x;
    zox_setv(zox_tst_vls_streamer, Position3D, position);
    zox_tst_vls_settled = 0;
    zox_tst_vls_frames = 0;
    zox_tst_vls_stage++;
}

byte zox_tst_vode_links_stream_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    const float chunk = length * zox_getv(terrain, BlockScale);
    zox_tst_vls_frames++;
    zox_tst_progress(zox_tst_vls_stage * 10000 + zox_tst_vls_frames);
    if (zox_tst_vls_stage == 0) {
        zox_tst_vls_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { 0, chunk, chunk * 0.5f });
        zox_setv(zox_tst_vls_streamer, StreamerLevel, 1);
        zox_tst_vls_stage = 1;
        return 0;
    }
    if (zox_tst_vls_stage == 1) {
        zox_tst_waiting = "the land to load, air for a bed and a door";
        if (!zox_tst_vls_settle(world, terrain)) {
            return 0;
        }
        zox_tst_check(zox_tst_vls_find(world, length), "no air for a bed across the x edge");
        zox_tst_vls_place(world);
        zox_tst_vls_stage = 2;
        zox_tst_vls_frames = 0;
        return 0;
    }
    if (zox_tst_vls_stage == 2) {
        zox_tst_waiting = "the bed and door's block voxes, their chunks saved";
        if (zox_tst_vl_wait(world, zox_tst_vls_frames, 30)) {
            return 0;
        }
        zox_tst_vls_checks(world);
        zox_tst_vl_check_saves(world);
        for (byte i = 0; i < zox_tst_vl_parts; i++) {
            zox_tst_vl_vode[i] = zox_tst_vl_vode_at(world, zox_tst_vl_base[i]);
        }
        zox_tst_vls_move(world, chunk * (terrain_lod_far * 2 + 4));
        return 0;
    }
    if (zox_tst_vls_stage == 3) {
        zox_tst_waiting = "their chunks unloaded, their block voxes gone";
        if (!zox_tst_vls_unloaded(world) && zox_tst_vls_frames < 1200) {
            return 0;
        }
        zox_tst_check(zox_tst_vls_unloaded(world), "their chunks or block voxes outlived the streamer leaving");
        zox_tst_vls_move(world, -chunk * (terrain_lod_far * 2 + 4));
        return 0;
    }
    if (zox_tst_vls_stage == 4) {
        zox_tst_waiting = "the streamer back, the bed and door found again";
        if (!zox_tst_vls_settle(world, terrain) || zox_tst_vl_wait(world, zox_tst_vls_frames, 10)) {
            return zox_tst_vls_frames > 1200 ? (zox_tst_vls_checks(world), 1) : 0;
        }
        zox_log("[tst] back in [%i] frames", zox_tst_vls_frames);
        zox_tst_vls_checks(world);
        zox_tst_vl_vode[0] = zox_tst_vl_vode_at(world, zox_tst_vl_base[0]);
        terrain_queue_voxel(world, terrain, zox_tst_vl_filler[0], 0, 0);
        zox_tst_vls_stage = 5;
        zox_tst_vls_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the bed gone with its filler";
    const byte gone = !terrain_voxel_at(world, terrain, zox_tst_vl_base[0]) && !zox_valid(zox_tst_vl_vode[0]);
    if (!gone && zox_tst_vls_frames < 300) {
        return 0;
    }
    zox_tst_check(gone && !zox_tst_vl_vode_at(world, zox_tst_vl_base[0]), "removing the bed's filler left its base or block vox");
    zox_tst_vl_links_ok(world, 1);
    zox_tst_vls_stage = 6;
    return 1;
}

void zox_tst_vode_links_stream_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vls_stage == 6, "it stopped at stage [%i]", zox_tst_vls_stage);
}

void zox_tsts_vode_links_stream(ecs* world) {
    zox_tst_add("vode_links_stream", zox_tst_vode_links_stream_ready, zox_tst_vode_links_stream_check, 300);
    zox_tst_set_setup("vode_links_stream", zox_tst_vode_links_stream_setup, 1);
}
