// tst: window_fit3, a centred 3D window fits between the taskbar and the action bar (huds3_window_pose)
//  - a short one stays at the menus' middle, its height kept
//  - a tall one (a status window's grid) moved down from under the taskbar, its top under it (the tab strip was over
//      its title: Quest play test)
//  - one taller than their gap shrunk to it; a window at an edge (the taskbar's own, anchored top) left there
//  - run: bash bsh/tst.sh window_fit3
static float zox_tst_window_fit3_pose(ecs* world, entity canvas, float2 anchor, float* height) {
    const entity window = zox_new();
    float3 position;
    float4 rotation;
    huds3_window_pose(world, window, canvas, anchor, height, &position, &rotation);
    const float y = zox_getv(window, FollowOffset).y;
    zox_delete(window);
    return y;
}

static byte zox_tst_window_fit3_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_window_fit3_check(ecs* world) {
    const entity player = zox_new();
    const entity canvas = zox_new();
    zox_link(world, canvas, PlayerLink, player);
    float height = 0.3f;
    float y = zox_tst_window_fit3_pose(world, canvas, float2_half, &height);
    zox_tst_check(y == 0 && height == 0.3f, "a short window moved [%.3f] or resized [%.3f]", y, height);
    height = 0.7f;
    y = zox_tst_window_fit3_pose(world, canvas, float2_half, &height);
    zox_tst_check(fabsf(y + height / 2 - huds3_window_top) < 0.001f && height == 0.7f,
        "a tall window's top [%.3f] isn't under the taskbar [%.3f]", y + height / 2, huds3_window_top);
    height = 2;
    y = zox_tst_window_fit3_pose(world, canvas, float2_half, &height);
    zox_tst_check(fabsf(height - (huds3_window_top - huds3_window_bottom)) < 0.001f && fabsf(y - height / 2 - huds3_window_bottom) < 0.001f,
        "a window taller than the gap is [%.3f] high from [%.3f], not fitted", height, y - height / 2);
    height = 0.7f;
    y = zox_tst_window_fit3_pose(world, canvas, (float2) { 0.5f, 1 }, &height);
    zox_tst_check(fabsf(y - 0.4f) < 0.001f && height == 0.7f, "a top window moved [%.3f] or resized [%.3f]", y, height);
    zox_delete(canvas);
    zox_delete(player);
}

void zox_tsts_window_fit3() {
    zox_tst_add("window_fit3", zox_tst_window_fit3_ready, zox_tst_window_fit3_check, 10);
}
