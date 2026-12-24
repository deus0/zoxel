// tst: camera_mode_presses, each press of F2 or R3 changes the camera's mode once, between first and third person, and
//  it stays there (third went to topdown: two presses to come back)
//  - on the test level, the real buttons through the actions: F2 four times on the keyboard, then R3 five times on a
//    pad, a second each; the crosshair shows in first person only
//  - third person last, play begun again (a pause, a dialogue ended) keeps it
//  - the view itself: tst player_camera
//  - run: bash bsh/tst.sh camera_mode_presses
#define zox_tst_cmp_presses 9
static int zox_tst_cmp_press = -1;      // -1 the keyboard's mode, then each press
static int zox_tst_cmp_frames = 0;
static int zox_tst_cmp_changes = 0;
static byte zox_tst_cmp_last = 0;
static double zox_tst_cmp_time = 0;

static void zox_tst_cmp_key(ecs* world, byte key, byte held) {
    const entity keyboard = zox_get_child_by_id(world, dbg_player, zox_id(Keyboard));
    keyboard_set_key(world, keyboard_get_key(world, keyboard, key), held);
}

byte zox_tst_camera_mode_presses_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (!zox_tst_cmp_time) {
        zox_tst_cmp_time = zox_current_time;
    }
    const double t = zox_current_time - zox_tst_cmp_time;
    const byte mode = zox_getv(zox_get_link(world, dbg_player, CameraLink), CameraState);
    const byte by_pad = zox_tst_cmp_press >= 4;
    zox_tst_waiting = "F2 and R3 pressed";
    zox_tst_progress((zox_tst_cmp_press + 1) * 100 + t * 10);
    // a device's first input only switches to it: a key, then the pad's stick, before their presses
    if (zox_tst_cmp_press < 0) {
        zox_tst_cmp_key(world, zox_key_left_shift, t < 0.2);
        if (t > 0.5) {
            zox_tst_cmp_press = 0;
            zox_tst_cmp_time = zox_current_time;
            zox_tst_cmp_last = mode;
        }
        return 0;
    }
    if (by_pad && !zox_tst_pad) {
        zox_tst_pad = zox_tst_spawn_pad(world, dbg_player);
        spawn_device_button(world, prefab_zevice_button, zox_tst_pad, zox_btn_right_stick_push, 6);
        zox_tst_cmp_time = zox_current_time + 1;
        return 0;
    }
    if (t < 0) {
        zox_tst_pad_stick = (float2) { 0, t < -0.9 ? 0.05f : 0 };
        return 0;
    }
    const byte held = zox_tst_cmp_press < zox_tst_cmp_presses && ++zox_tst_cmp_frames < 6;
    if (by_pad) {
        zox_tst_pad_held[zox_btn_right_stick_push] = held;
    } else {
        zox_tst_cmp_key(world, zox_key_F2, held);
    }
    zox_tst_cmp_changes += mode != zox_tst_cmp_last;
    zox_tst_cmp_last = mode;
    if (t < 1) {
        return 0;
    }
    // the last press's third person is held to as play begins again
    const byte again = zox_tst_cmp_press == zox_tst_cmp_presses;
    const byte wanted = !again && zox_tst_cmp_press % 2 ? zox_camera_state_first_person : zox_camera_state_third_person;
    const entity crosshair = zox_get_child_by_id(world, zox_get_link(world, dbg_player, CanvasLink), zox_id(Crosshair));
    zox_log("[tst] [metric] camera_mode_presses: press [%i] by [%s], camera state [%i] in [%i] changes",
        zox_tst_cmp_press + 1, again ? "none" : by_pad ? "R3" : "F2", mode, zox_tst_cmp_changes);
    zox_tst_check(zox_getv(dbg_player, PlayerState) == zox_player_state_playing, "press [%i]: it isn't playing",
        zox_tst_cmp_press + 1);
    zox_tst_check(mode == wanted && zox_tst_cmp_changes == !again, "press [%i] left camera state [%i], not [%i], in [%i] changes",
        zox_tst_cmp_press + 1, mode, wanted, zox_tst_cmp_changes);
    zox_tst_check(zox_valid(crosshair) && zox_has(crosshair, Invisible) == (mode != zox_camera_state_first_person),
        "press [%i]: the crosshair's wrong for camera state [%i]", zox_tst_cmp_press + 1, mode);
    zox_tst_cmp_time = zox_current_time;
    zox_tst_cmp_frames = zox_tst_cmp_changes = 0;
    if (++zox_tst_cmp_press == zox_tst_cmp_presses) {
        zox_setv(dbg_player, PlayerStateTarget, zox_player_state_play_trigger);
    }
    return again;
}

void zox_tst_camera_mode_presses_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_cmp_press > zox_tst_cmp_presses, "it stopped at press [%i]", zox_tst_cmp_press + 1);
}

void zox_tsts_camera_mode_presses(ecs* world) {
    (void) world;
    zox_tst_add("camera_mode_presses", zox_tst_camera_mode_presses_ready, zox_tst_camera_mode_presses_check, 60);
    zox_tst_set_game("camera_mode_presses");
    zox_tst_set_setup("camera_mode_presses", zox_tst_level_setup, 0);
}
