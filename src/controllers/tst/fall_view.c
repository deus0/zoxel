// manual test: fall_view, a first person player shoved off its feet: its view goes over with its head and comes back up
//  with it (bones/sys/balance.c)
//  - on the test level, at a fixed step, shoved from behind (physics3_kick)
//  - it falls and gets up, its movement back; the view turns with it, never faster than a head could, never into the
//    ground, and ends as it was
//  - fall_view_down.bmp as it lies
//  - run: bash bsh/tst.sh fall_view
#define zox_tst_fv_shove 14.0f      // metres a second
#define zox_tst_fv_fastest 14.0f    // radians a second
static int zox_tst_fv_frame = 0;
static float4 zox_tst_fv_from, zox_tst_fv_was;
static float zox_tst_fv_turned = 0, zox_tst_fv_quickest = 0, zox_tst_fv_after = 10;
static int zox_tst_fv_in = 0, zox_tst_fv_up_frame = -1;
static byte zox_tst_fv_most = 0, zox_tst_fv_locked = 1;

byte zox_tst_fall_view_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity skeleton = get_skeleton(world, character);
    const entity camera = zox_tst_head_camera(world, skeleton);
    if (!zox_valid(camera) || !zox_has(skeleton, SimulationNear)) {
        zox_tst_waiting = "the player's first person camera, its parts bodies";
        return 0;
    }
    zox_tst_waiting = "it to fall and get up";
    const float4 view = zox_getv(camera, Rotation3D);
    const int f = ++zox_tst_fv_frame;
    if (f < 90) {
        return 0;
    }
    if (f == 90) {
        zox_tst_fv_from = zox_tst_fv_was = view;
        physics3_kick(world, character, float3_scale(float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 }), zox_tst_fv_shove));
        return 0;
    }
    const byte state = zox_get(skeleton, Balance)->value.state;
    zox_tst_fv_most = state > zox_tst_fv_most ? state : zox_tst_fv_most;
    zox_tst_fv_turned = fmaxf(zox_tst_fv_turned, quaternion_angle(quaternion_rotate(quaternion_inverse(zox_tst_fv_from), view)));
    zox_tst_fv_quickest = fmaxf(zox_tst_fv_quickest, quaternion_angle(quaternion_rotate(quaternion_inverse(zox_tst_fv_was), view)) * 60);
    zox_tst_fv_was = view;
    zox_tst_fv_in += terrain_voxel_at(world, local_terrain, real_position_to_block_position(zox_getv(camera, Position3D), zox_getv(local_terrain, BlockScale))) > 0;
    if (state == balance_down && zox_get(skeleton, Balance)->value.time > 0.4f && !zox_screenshot_request[0] && zox_tst_fv_up_frame < 0) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("fall_view_down.bmp"));
        zox_tst_fv_up_frame = 0;
    }
    if (zox_tst_fv_most >= balance_falling && state == balance_steady && zox_tst_fv_up_frame <= 0) {
        zox_tst_fv_up_frame = f - 90;
    }
    if (f < 390) {
        return 0;
    }
    zox_tst_fv_after = quaternion_angle(quaternion_rotate(quaternion_inverse(zox_tst_fv_from), view));
    zox_tst_fv_locked = zox_has(character, DisableMovement);
    return 1;
}

void zox_tst_fall_view_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] fall_view: up again in [%.2f] seconds, the view turned [%.2f] radians, at most [%.2f] a second, in a block [%i] frames, [%.3f] off after",
        zox_tst_fv_up_frame / 60.0f, zox_tst_fv_turned, zox_tst_fv_quickest, zox_tst_fv_in, zox_tst_fv_after);
    zox_tst_check(zox_tst_fv_most >= balance_down, "shoved it didn't fall, its worst state [%i]", zox_tst_fv_most);
    zox_tst_check(zox_tst_fv_up_frame > 0 && !zox_tst_fv_locked, "it isn't up with its movement back");
    zox_tst_check(zox_tst_fv_turned > 0.8f, "its view didn't go over with it [%.2f]", zox_tst_fv_turned);
    zox_tst_check(zox_tst_fv_quickest < zox_tst_fv_fastest, "its view snapped [%.2f] radians a second", zox_tst_fv_quickest);
    zox_tst_check(zox_tst_fv_in == 0, "its view was in a block [%i] frames", zox_tst_fv_in);
    zox_tst_check(zox_tst_fv_after < 0.05f, "up again its view is [%.3f] radians off", zox_tst_fv_after);
}

void zox_tsts_fall_view(ecs* world) {
    (void) world;
    zox_tst_add("fall_view", zox_tst_fall_view_ready, zox_tst_fall_view_check, 60);
    zox_tst_set_manual("fall_view");
    zox_tst_set_game("fall_view");
    zox_tst_set_setup("fall_view", zox_tst_level_setup, 0);
}
