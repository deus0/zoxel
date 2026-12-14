// tst: xr_wall_lids, the eyes inside a block close the lids to black and open them out of it (doc/design/vr.md Heads
//  in walls, fun/body.c xr_wall_lids_update, drawn by eye_render.c)
//  - xr_stick's fixture (a character on a bare floor, the simulator's head), the body held still (no clip, no gravity)
//  - a solid block put where the eyes are: the lids shut within half a second; taken away: open again
//  - run: bash bsh/tst.sh xr_wall_lids
int zox_tst_xwl_frame = 0;
int3 zox_tst_xwl_block;
float zox_tst_xwl_in = -1, zox_tst_xwl_out = -1;     // the lids after the eyes were in the block, then out

// sets a block of the fixture's terrain (its chunks are bare octrees)
static inline void zox_tst_xwl_set(ecs* world, int3 block, byte value) {
    const byte depth = zox_getv(zox_tst_xs_terrain, NodeDepth);
    const int length = octree_size(depth);
    const int3 chunk_position = block_position_to_chunk_position(block, depth);
    const entity chunk = int3_hashmap_get(zox_get(zox_tst_xs_terrain, ChunkLinks)->value, chunk_position);
    const byte3 local = { block.x - chunk_position.x * length, block.y - chunk_position.y * length, block.z - chunk_position.z * length };
    set_VoxelNode(zox_getm(chunk, VoxelNode), depth, local, value);
}

byte zox_tst_xr_wall_lids_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    const int f = zox_tst_xwl_frame++;
    if (f == 0) {
        zox_add(character, NoClip);
        zox_add(character, DisableGravity);
        zox_setv(character, Velocity3D, float3_zero);
        zox_tst_xwl_block = real_position_to_block_position(zox_tst_xr_body_eyes(), zox_tst_xs_scale);
        zox_tst_xwl_set(world, zox_tst_xwl_block, 1);
        zox_tst_waiting = "the lids to close in the block";
        return 0;
    }
    if (f == 36) {
        zox_tst_xwl_in = xr_wall_lids;
        zox_tst_xwl_set(world, zox_tst_xwl_block, 0);
        zox_tst_waiting = "the lids to open out of it";
    }
    if (f == 72) {
        zox_tst_xwl_out = xr_wall_lids;
        return 1;
    }
    return 0;
}

void zox_tst_xr_wall_lids_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] xr_wall_lids: in a block [%.3f], out of it [%.3f]", zox_tst_xwl_in, zox_tst_xwl_out);
    zox_tst_check(zox_tst_xwl_in >= 1, "the eyes in a block, the lids [%.3f], not shut", zox_tst_xwl_in);
    zox_tst_check(zox_tst_xwl_out == 0, "the eyes out of the block, the lids [%.3f], not open", zox_tst_xwl_out);
}

void zox_tsts_xr_wall_lids(ecs* world) {
    zox_tst_add("xr_wall_lids", zox_tst_xr_wall_lids_ready, zox_tst_xr_wall_lids_check, 60);
    zox_tst_set_setup("xr_wall_lids", zox_tst_xr_stick_setup, 1);
}
