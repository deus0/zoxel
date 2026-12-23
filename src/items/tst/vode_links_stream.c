// tst: vode_links_stream, a wide and a tall block vox across chunk edges in streamed land, the streamer leaves and
//  comes back
//  - a world of its own (world_only.c) and a streamer; the fixture's own blocks (vox_blocks.c, no realm content): the
//    wide one's base and filler either side of an x chunk edge, the tall one's base and top either side of a y edge
//    where there's air (else within a chunk, logged)
//  - the streamer goes far (their chunks unloaded, their block voxes gone with them) and back (loaded from their saves)
//  - then the same state checks as vode_links_unload (vode_links.c): parts, lookups, no dangling links; and removing
//    the wide one's filler takes its base and block vox
//  - streamed back in, their block voxes fade in (seen hidden, MeshFade over half: rendering/sys/mesh_fade.c)
//  - run: bash bsh/tst.sh vode_links_stream
byte zox_tst_vls_stage = 0;
int zox_tst_vls_frames = 0;
int zox_tst_vls_settled = 0;
int zox_tst_vls_fading = 0;     // block voxes seen hidden, fading in (the probe)
entity zox_tst_vls_streamer = 0;

void zox_tst_vode_links_stream_setup() {
    zox_tst_world_setup();
    mesh_fade_time = 2;     // fades long enough to be seen at a test's frame rate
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

// the wide one across the x edge at x 0, the tall one across a y edge if there's air, the highest air found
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
        zox_log("[tst] no air across a y chunk edge, the tall block is within a chunk");
    }
    zox_tst_vl_chunks = 0;
    for (byte i = 0; i < zox_tst_vl_parts; i++) {
        zox_tst_vls_add_chunk(zox_tst_vl_base[i], length);
        zox_tst_vls_add_chunk(zox_tst_vl_filler[i], length);
    }
    return found;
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
        zox_tst_vls_streamer = spawn_streamer(world, prefab_streamer, terrain, (float3) { chunk * 0.5f, chunk * 1.5f, chunk * 0.5f });
        zox_setv(zox_tst_vls_streamer, StreamerLevel, stream_level_tunk);
        zox_tst_vls_stage = 1;
        return 0;
    }
    if (zox_tst_vls_stage == 1) {
        zox_tst_waiting = "the land to load, air for a wide and a tall block";
        if (!zox_tst_vls_settle(world, terrain)) {
            return 0;
        }
        zox_tst_check(zox_tst_vls_find(world, length), "no air for the wide block across the x edge");
        zox_tst_vl_place_one(world, 0);
        zox_tst_vl_place_one(world, 1);
        zox_tst_vls_stage = 2;
        zox_tst_vls_frames = 0;
        return 0;
    }
    if (zox_tst_vls_stage == 2) {
        zox_tst_waiting = "the wide and tall blocks' block voxes, their chunks saved";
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
        zox_tst_waiting = "the streamer back, the wide and tall blocks found again";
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
    zox_tst_waiting = "the wide block gone with its filler";
    const byte gone = !terrain_voxel_at(world, terrain, zox_tst_vl_base[0]) && !zox_valid(zox_tst_vl_vode[0]);
    if (!gone && zox_tst_vls_frames < 300) {
        return 0;
    }
    zox_tst_check(gone && !zox_tst_vl_vode_at(world, zox_tst_vl_base[0]), "removing the wide block's filler left its base or block vox");
    zox_tst_vl_links_ok(world, 1);
    zox_tst_vls_stage = 6;
    return 1;
}

void zox_tst_vode_links_stream_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_vls_stage == 6, "it stopped at stage [%i]", zox_tst_vls_stage);
    zox_log("[tst] [metric] block voxes seen fading in [%i]", zox_tst_vls_fading);
    zox_tst_check(zox_tst_vls_fading > 0, "no block vox streamed in was seen hidden, fading in");
}

// block voxes streamed in, hidden and fading in
void tst_vls_fade_probe_system(iter* it) {
    zox_sys_on_begin();
    if (!zox_tst_active || zox_tst_active->check != zox_tst_vode_links_stream_check) {
        return;
    }
    zox_sys_begin();
    zox_sys_in(MeshFade);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(MeshFade, fade);
        zox_tst_vls_fading += fade->value > 0.5f;
    }
    zox_sys_on_end();
} zoxd_system(tst_vls_fade_probe_system);

void zox_tsts_vode_links_stream(ecs* world) {
    zox_tst_add("vode_links_stream", zox_tst_vode_links_stream_ready, zox_tst_vode_links_stream_check, 300);
    zox_tst_set_setup("vode_links_stream", zox_tst_vode_links_stream_setup, 1);
    zox_system_1(
        tst_vls_fade_probe_system,
        zoxp_render,
        [in] rendering.MeshFade,
        [none] rendering.MeshFading,
        [none] !rendering.MeshFadeOut,
        [none] blocks.VoxelLocalPosition
    );
}
