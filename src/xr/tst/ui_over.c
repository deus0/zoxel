// tst: xr_ui_over, the player's own 3D uis draw over the world, those placed in it hide behind walls (eye_render.c
//  xr_eye_uis; Quest: the home's window drawn over the pause menu)
//  - in play on the huds fixture, a wall (a cube) 0.3m ahead: a canvas in the world 0.5m ahead (a name label's kind)
//    hidden by it; a window's canvas 1.2m ahead (huds3_spawn_root) drawn over it, its pixels the same as without it;
//    the pause menu the player's own too
//  - shots (tst/xr_ui_over_<n>.bmp, the left eye's middle measured): the label, the label walled, the window, the
//    window walled, the pause menu walled (to look at), the label walled under the lids nearly shut (a head in a wall: the
//    world's uis showed on the lids, those behind walls too)
//  - xr_ui_over_nopost: the same with post processing off, each eye drawn straight into its image (no eye target):
//    on vulkan y flipped (runtime.c xr_direct_flip_y), its triangles' fronts clockwise; with the winding unchanged
//    every 3D ui's front was culled, none drawn (the Quest: the world's labels gone with post processing off)
//  - run: bash bsh/tst.sh xr_ui_over, bash bsh/tst.sh xr_ui_over_nopost --vulkan
#define zox_tst_xr_uo_shots 6
#define zox_tst_xr_uo_wait 12       // frames to settle before a shot
#define zox_tst_xr_uo_wait_menu 60  // the pause menu eases in, shots 4 and 5 wait longer
int zox_tst_xr_uo_stage = 0;    // the shot being set up and taken
int zox_tst_xr_uo_frames = 0;
byte zox_tst_xr_uo_shot = 0;    // its shot asked for
entity zox_tst_xr_uo_wall = 0;
entity zox_tst_xr_uo_canvas = 0;
byte zox_tst_xr_uo_over[3] = { 1, 0, 0 };     // drawn over the world: the label, the window, the pause menu
float3 zox_tst_xr_uo_mean[zox_tst_xr_uo_shots];

static inline void zox_tst_xr_uo_path(char* path, int size, int shot) {
    char name[32];
    snprintf(name, sizeof(name), "xr_ui_over_%i.bmp", shot);
    snprintf(path, size, "%s", zox_tst_path(name));
}

// the left eye's middle, its mean colour
static void zox_tst_xr_uo_measure(int shot) {
    char path[256];
    zox_tst_xr_uo_path(path, sizeof(path), shot);
    int2 size;
    byte* pixels = zox_load_bmp(path, &size);
    if (!pixels) {
        return;
    }
    const int r = size.x / 80;
    double sum[3] = { 0, 0, 0 };
    for (int y = size.y / 2 - r; y < size.y / 2 + r; y++) {
        for (int x = size.x / 4 - r; x < size.x / 4 + r; x++) {
            const byte* p = zox_tst_pixel(pixels, size, x, y);
            for (int c = 0; c < 3; c++) {
                sum[c] += p[c];
            }
        }
    }
    const double total = 4.0 * r * r;
    zox_tst_xr_uo_mean[shot] = (float3) { sum[0] / total, sum[1] / total, sum[2] / total };
    zox_log("[tst] xr_ui_over shot [%i]: mean [%.1f %.1f %.1f]", shot, zox_tst_xr_uo_mean[shot].x,
        zox_tst_xr_uo_mean[shot].y, zox_tst_xr_uo_mean[shot].z);
    free(pixels);
}

// distance metres ahead of the head
static float3 zox_tst_xr_uo_ahead(ecs* world, float distance) {
    float3 at;
    float4 rotation;
    huds3_pose(world, zox_players[0], distance, &at, &rotation);
    return at;
}

// a solid canvas: in the world (a name label's kind), green, or the player's own (a window's), red
static entity zox_tst_xr_uo_spawn(ecs* world, byte own) {
    const int2 size = int2_single(32);
    const entity player = zox_players[0];
    const entity e = own ? huds3_spawn_root(world, player, zox_get_link(world, player, CanvasLink), size, 0.3f) :
        spawn_canvas3(world, prefab_canvas3, zox_tst_xr_uo_ahead(world, 0.5f), 0.2f, size);
    const color fill = own ? (color) { 255, 0, 0, 255 } : (color) { 0, 255, 0, 255 };
    spawn_uic(world, prefab_frame3, e, float2_centre, int2_zero, size, size, fill, fill);
    return e;
}

// the shot's scene: the label (0, 1, 5), the window (2, 3), the pause menu (4); the wall in 1, 3, 4 and 5, the lids in 5;
//  0 till it's up
static byte zox_tst_xr_uo_set(ecs* world, int shot) {
    if (!zox_valid(zox_tst_xr_uo_wall)) {
        zox_tst_xr_uo_wall = spawn_cube(world, prefab_cube, float3_zero, 0.15f);
        zox_setv(zox_tst_xr_uo_wall, Color, ((color) { 0, 0, 255, 255 }));
    }
    const float3 away = { 0, -1000, 0 };
    zox_setv(zox_tst_xr_uo_wall, Position3D, shot % 2 || shot == 4 ? zox_tst_xr_uo_ahead(world, 0.3f) : away);
    if ((shot == 2 || shot == 4) && zox_tst_xr_uo_frames == 1 && zox_valid(zox_tst_xr_uo_canvas)) {
        zox_delete(zox_tst_xr_uo_canvas);
        zox_tst_xr_uo_canvas = 0;
    }
    if ((shot < 4 || shot == 5) && !zox_valid(zox_tst_xr_uo_canvas)) {
        zox_tst_xr_uo_canvas = zox_tst_xr_uo_spawn(world, shot >= 2 && shot < 5);
    }
    zox_setv(xr_camera, CameraLids, shot == 5 ? 0.95f : 0);   // nearly shut: the top lid past the eye's middle
    // paused in 4, resumed in 5
    xr_script_buttons[zox_btn_start] = shot >= 4 && zox_tst_xr_uo_frames >= 2 && zox_tst_xr_uo_frames < 6;
    if (shot == 4 && !zox_valid(get_pause_menu(world))) {
        zox_tst_waiting = "the pause menu";
        return 0;
    }
    if (shot == 5 && zox_valid(get_pause_menu(world))) {
        zox_tst_waiting = "the pause menu closed";
        return 0;
    }
    return 1;
}

byte zox_tst_xr_ui_over_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const int shot = zox_tst_xr_uo_stage;
    const int f = ++zox_tst_xr_uo_frames;
    zox_tst_progress(shot * 1000 + f);
    if (!zox_tst_xr_uo_set(world, shot)) {
        return f > 400;
    }
    zox_tst_waiting = "the shots";
    // a while to settle (the menu's lerps), then the shot, then measured
    if (f < (shot == 4 || shot == 5 ? zox_tst_xr_uo_wait_menu : zox_tst_xr_uo_wait) || zox_screenshot_request[0]) {
        return 0;
    }
    if (!zox_tst_xr_uo_shot) {
        zox_tst_xr_uo_path(zox_screenshot_request, sizeof(zox_screenshot_request), shot);
        zox_tst_xr_uo_shot = 1;
        return 0;
    }
    const entity shown = shot == 4 ? get_pause_menu(world) : zox_tst_xr_uo_canvas;
    if (shot < 5) {
        zox_tst_xr_uo_over[shot / 2] = canvas3_over_world(world, shown);
    }
    zox_tst_xr_uo_measure(shot);
    zox_tst_xr_uo_frames = 0;
    zox_tst_xr_uo_shot = 0;
    return ++zox_tst_xr_uo_stage == zox_tst_xr_uo_shots;
}

static inline float zox_tst_xr_uo_difference(float3 a, float3 b) {
    return fabsf(a.x - b.x) + fabsf(a.y - b.y) + fabsf(a.z - b.z);
}

void zox_tst_xr_ui_over_check(ecs* world) {
    (void) world;
    const float3* mean = zox_tst_xr_uo_mean;
    const byte* over = zox_tst_xr_uo_over;
    zox_tst_check(!over[0], "a canvas in the world counted as the player's");
    zox_tst_check(over[1], "a window's canvas isn't the player's own (drawn over the world)");
    zox_tst_check(over[2], "the pause menu isn't the player's own (drawn over the world)");
    zox_tst_check(mean[0].y > mean[0].x + 60 && mean[0].y > mean[0].z + 60, "the label isn't seen [%.1f %.1f %.1f]",
        mean[0].x, mean[0].y, mean[0].z);
    zox_tst_check(mean[1].z > mean[1].x + 60 && mean[1].z > mean[1].y + 60, "the label wasn't hidden by the wall [%.1f %.1f %.1f]",
        mean[1].x, mean[1].y, mean[1].z);
    zox_tst_check(mean[2].x > mean[2].y + 60 && mean[2].x > mean[2].z + 60, "the window isn't seen [%.1f %.1f %.1f]",
        mean[2].x, mean[2].y, mean[2].z);
    zox_tst_check(mean[5].x < 20 && mean[5].y < 20 && mean[5].z < 20, "the label showed on the lids [%.1f %.1f %.1f]",
        mean[5].x, mean[5].y, mean[5].z);
    zox_tst_check(zox_tst_xr_uo_difference(mean[2], mean[3]) < 12, "the wall showed over the window [%.1f %.1f %.1f] from [%.1f %.1f %.1f]",
        mean[3].x, mean[3].y, mean[3].z, mean[2].x, mean[2].y, mean[2].z);
}

void zox_tst_xr_ui_over_nopost_setup() {
    zox_tst_xr_stick_setup();
    zox_disable_post_processing = 1;
}

void zox_tsts_xr_ui_over(ecs* world) {
    zox_tst_add("xr_ui_over", zox_tst_xr_ui_over_ready, zox_tst_xr_ui_over_check, 120);
    zox_tst_set_setup("xr_ui_over", zox_tst_xr_stick_setup, 1);
    zox_tst_add("xr_ui_over_nopost", zox_tst_xr_ui_over_ready, zox_tst_xr_ui_over_check, 120);
    zox_tst_set_setup("xr_ui_over_nopost", zox_tst_xr_ui_over_nopost_setup, 1);
    // square: a wide window moves what's straight ahead off each eye's middle, where the shots are read
    zox_tst_set_args("xr_ui_over", "--window 240x240");
    zox_tst_set_args("xr_ui_over_nopost", "--window 240x240");
    zox_tst_set_vulkan("xr_ui_over_nopost");
}
