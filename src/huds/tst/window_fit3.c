// tst: window_fit3, a centred 3D window fits between the taskbar and the action bar (huds3_window_pose)
//  - a short one at the menus' middle (a little under the eyes), its height kept
//  - a tall one (the options, a status window's grid) shrunk to the menus' tallest, its top under the taskbar (the tab
//      strip was over its title, the options filled the view: Quest play tests)
//  - one taller than their gap shrunk to it; a window at an edge (the taskbar's own, anchored top) left there, but
//      capped to the menus' size too (a dialogue, anchored high, kept its 2D size: past the view on the Quest)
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
    float height = 0.2f;
    float y = zox_tst_window_fit3_pose(world, canvas, float2_half, &height);
    zox_tst_check(fabsf(y - huds3_window_middle) < 0.001f && height == 0.2f, "a short window at [%.3f] or resized [%.3f]", y, height);
    height = 0.7f;
    y = zox_tst_window_fit3_pose(world, canvas, float2_half, &height);
    zox_tst_check(fabsf(height - huds3_window_height_max) < 0.001f && fabsf(y - huds3_window_middle) < 0.001f
        && y + height / 2 <= huds3_window_top, "a tall window [%.3f] high at [%.3f], not shrunk to the menus' tallest", height, y);
    height = 2;
    y = zox_tst_window_fit3_pose(world, canvas, float2_half, &height);
    zox_tst_check(fabsf(height - huds3_window_height_max) < 0.001f && y - height / 2 >= huds3_window_bottom,
        "a window taller than the gap is [%.3f] high from [%.3f], not fitted", height, y - height / 2);
    height = 0.7f;
    y = zox_tst_window_fit3_pose(world, canvas, (float2) { 0.5f, 1 }, &height);
    zox_tst_check(fabsf(y - 0.4f) < 0.001f && fabsf(height - huds3_window_height_max) < 0.001f,
        "a top window moved [%.3f] or not capped [%.3f] (a dialogue's anchored high: it kept its 2D size)", y, height);
    zox_delete(canvas);
    zox_delete(player);
}

void zox_tsts_window_fit3() {
    zox_tst_add("window_fit3", zox_tst_window_fit3_ready, zox_tst_window_fit3_check, 10);
}
