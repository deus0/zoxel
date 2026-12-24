// tst: xr_ui_steady, the 3D uis draw the same, frame to frame, with nothing moving (Quest play test: they flickered)
//  - in play on the huds fixture, the head still: a name label's kind in the world 1m ahead (a frame, its text one mesh
//    from a glyph map) and the player's game menus, a big cube behind them (the world's own changes out of the shots),
//    the body held still
//  - the elements drawn each frame (zox_drawn_elements3) the same for 60 frames
//  - shots (tst/xr_ui_steady_<n>.bmp) of frames in a row, each eye's middle the same pixels as the shot before
//  - run: bash bsh/tst.sh xr_ui_steady
#define zox_tst_xr_us_shots 4
#define zox_tst_xr_us_settle 120        // frames before counting (the menus' lerps in)
#define zox_tst_xr_us_counted 60
int zox_tst_xr_us_frames = 0;
int zox_tst_xr_us_shot = 0;
int zox_tst_xr_us_differ[zox_tst_xr_us_shots];     // pixels differing from the shot before
uint zox_tst_xr_us_drawn_last = 0;
int zox_tst_xr_us_drawn_first = -1;                 // elements drawn the first frame counted
int zox_tst_xr_us_drawn_changes = 0;                // frames that drew another count

static inline void zox_tst_xr_us_path(char* path, int size, int shot) {
    char name[32];
    snprintf(name, sizeof(name), "xr_ui_steady_%i.bmp", shot);
    snprintf(path, size, "%s", zox_tst_path(name));
}

// the shot's pixels differing from the one before's, in each eye's middle half
static int zox_tst_xr_us_compare(int shot) {
    char path_a[256], path_b[256];
    zox_tst_xr_us_path(path_a, sizeof(path_a), shot - 1);
    zox_tst_xr_us_path(path_b, sizeof(path_b), shot);
    int2 size_a, size_b;
    byte* a = zox_load_bmp(path_a, &size_a);
    byte* b = zox_load_bmp(path_b, &size_b);
    int differ = -1;
    if (a && b && int2_equals(size_a, size_b)) {
        differ = 0;
        const int eye = size_a.x / 2;
        for (int y = size_a.y / 4; y < size_a.y * 3 / 4; y++) {
            for (int x = 0; x < size_a.x; x++) {
                if (x % eye < eye / 4 || x % eye >= eye * 3 / 4) {
                    continue;
                }
                const byte* p = zox_tst_pixel(a, size_a, x, y);
                const byte* q = zox_tst_pixel(b, size_b, x, y);
                differ += abs(p[0] - q[0]) + abs(p[1] - q[1]) + abs(p[2] - q[2]) > 24;
            }
        }
    }
    free(a);
    free(b);
    return differ;
}

static void zox_tst_xr_us_spawn(ecs* world, entity player) {
    float3 at;
    float4 rotation;
    huds3_pose(world, player, 3, &at, &rotation);
    const entity cube = spawn_cube(world, prefab_cube, at, 3);
    zox_setv(cube, Color, ((color) { 40, 40, 90, 255 }));
    huds3_pose(world, player, 1, &at, &rotation);
    const entity label = spawn_label3(world, "Zox lvl 9", 32, (color) { 0, 0, 0, 155 }, (color) { 55, 55, 55, 155 },
        (color) { 255, 255, 255, 233 }, (color) { 255, 255, 255, 233 }, zox_ui_scale3 * 1.6f, 0, 0,
        prefab_text3_mapped).x;
    zox_setv(label, Position3D, at);
    spawn_player_menu_body(world, player);
}

byte zox_tst_xr_ui_steady_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const int f = ++zox_tst_xr_us_frames;
    zox_tst_progress(f);
    // each frame 1/60s: its settle and its shots are at the same moments on any machine
    zox_delta_time_override = 1 / 60.0;
    zox_delta_time_override_count = 2;
    if (f == 1) {
        zox_tst_xr_us_spawn(world, zox_players[0]);
        // the body held still (it settled by a hundred thousandth of a metre a frame, a row of pixels on an edge)
        const entity character = xr_body_character(world);
        zox_add(character, NoClip);
        zox_add(character, DisableGravity);
        zox_setv(character, Velocity3D, float3_zero);
        // the stat bars stay: idle 5 seconds they hide, by the clock, and a slow machine counted across it
        zox_each_begin(AutoHide);
            zox_setv(e, AutoHide, 1000);
        zox_each_end();
    }
    zox_tst_waiting = "the frames counted, then the shots";
    // a frame's elements drawn (the last frame's render)
    const int drawn = zox_drawn_elements3 - zox_tst_xr_us_drawn_last;
    zox_tst_xr_us_drawn_last = zox_drawn_elements3;
    if (f > zox_tst_xr_us_settle && f <= zox_tst_xr_us_settle + zox_tst_xr_us_counted) {
        if (zox_tst_xr_us_drawn_first < 0) {
            zox_tst_xr_us_drawn_first = drawn;
        }
        zox_tst_xr_us_drawn_changes += drawn != zox_tst_xr_us_drawn_first;
        return 0;
    }
    if (f <= zox_tst_xr_us_settle) {
        return 0;
    }
    // a shot a frame, each asked for once the last's saved
    if (zox_screenshot_request[0]) {
        return f > zox_tst_xr_us_settle * 4;
    }
    const int shot = zox_tst_xr_us_shot;    // the shots taken
    if (shot > 1) {
        zox_tst_xr_us_differ[shot - 2] = zox_tst_xr_us_compare(shot - 1);
        zox_log("[tst] xr_ui_steady: shot [%i] differs from the last in [%i] pixels", shot - 1, zox_tst_xr_us_differ[shot - 2]);
    }
    if (shot == zox_tst_xr_us_shots) {
        return 1;
    }
    zox_tst_xr_us_path(zox_screenshot_request, sizeof(zox_screenshot_request), shot);
    zox_tst_xr_us_shot++;
    return 0;
}

void zox_tst_xr_ui_steady_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_ui_steady: [%i] elements drawn a frame, [%i] of [%i] frames drew another count",
        zox_tst_xr_us_drawn_first, zox_tst_xr_us_drawn_changes, zox_tst_xr_us_counted);
    zox_tst_check(zox_tst_xr_us_drawn_first > 0, "no 3D ui elements drawn");
    zox_tst_check(!zox_tst_xr_us_drawn_changes, "[%i] frames drew another count of elements", zox_tst_xr_us_drawn_changes);
    for (int i = 0; i < zox_tst_xr_us_shots - 1; i++) {
        zox_tst_check(zox_tst_xr_us_differ[i] == 0, "frame [%i] drew [%i] pixels differently from the one before", i + 1,
            zox_tst_xr_us_differ[i]);
    }
}

// no sky: its grain moves frame to frame
static void zox_tst_xr_us_setup() {
    zox_tst_xr_stick_setup();
    noskybox = 1;
}

void zox_tsts_xr_ui_steady(ecs* world) {
    zox_tst_add("xr_ui_steady", zox_tst_xr_ui_steady_ready, zox_tst_xr_ui_steady_check, 120);
    zox_tst_set_setup("xr_ui_steady", zox_tst_xr_us_setup, 1);
}
