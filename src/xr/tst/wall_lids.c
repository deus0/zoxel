// tst: xr_wall_lids, the eyes inside a block close the lids to black and open them out of it (doc/design/vr.md Heads
//  in walls, fun/body.c xr_wall_lids_update, drawn by eye_render.c)
//  - the XR body fixture (body_fixture.c: a character on a bare floor, the simulator's head), the body held still
//    (no clip, no gravity)
//  - a solid block put where the eyes are: the lids shut within half a second; taken away: open again (seconds, not
//    frames: with rendering off a fast runner's 36 frames were 0.09s, the lids part way)
//  - run: bash bsh/tst.sh xr_wall_lids
#define zox_tst_xwl_wait 0.5     // seconds, the lids' time to shut or open (8 a second, xr_wall_lids_rate)
int zox_tst_xwl_stage = 0;
double zox_tst_xwl_time = 0;
int3 zox_tst_xwl_block;
float zox_tst_xwl_in = -1, zox_tst_xwl_out = -1;     // the lids after the eyes were in the block, then out

byte zox_tst_xr_wall_lids_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (zox_tst_xwl_stage == 0) {
        zox_tst_xwl_stage = 1;
        zox_tst_xwl_time = zox_current_time;
        zox_add(character, NoClip);
        zox_add(character, DisableGravity);
        zox_setv(character, Velocity3D, float3_zero);
        zox_tst_xwl_block = real_position_to_block_position(zox_tst_xr_body_eyes(), zox_tst_xs_scale);
        zox_tst_xs_set_voxel(world, zox_tst_xs_terrain, zox_tst_xwl_block, 1);
        zox_tst_waiting = "the lids to close in the block";
        return 0;
    }
    if (zox_current_time - zox_tst_xwl_time < zox_tst_xwl_wait) {
        return 0;
    }
    if (zox_tst_xwl_stage == 1) {
        zox_tst_xwl_stage = 2;
        zox_tst_xwl_time = zox_current_time;
        zox_tst_xwl_in = xr_wall_lids;
        zox_tst_xs_set_voxel(world, zox_tst_xs_terrain, zox_tst_xwl_block, 0);
        zox_tst_waiting = "the lids to open out of it";
        return 0;
    }
    zox_tst_xwl_out = xr_wall_lids;
    return 1;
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
