// tst: touch_punch, punching by the touch attack button holds the view still
//  - in a game, fake fingers (zox_touch_fake): a tap first, it switches the device mode to touchscreen
//  - the attack button's pressed, the thumb drifting over it as it's held, then let go: the character swings
//  - level, then looking up (the upper body leans back, look_lean_system): the first person camera and the character
//    keep their turn through the whole swing, the body's twist into the punch is only the body's
//  - run: bash bsh/tst.sh touch_punch
#define zox_tst_tpu_looks 2
static const float zox_tst_tpu_pitches[zox_tst_tpu_looks] = { 0, 1.05f };   // radians, up positive
static int zox_tst_tpu_stage = 0;
static int zox_tst_tpu_frames = 0;
static int zox_tst_tpu_look = 0;
static double zox_tst_tpu_at = 0;
static float2 zox_tst_tpu_button;
static byte zox_tst_tpu_found = 0;
static int zox_tst_tpu_apart = 0;           // how far the attack button is over the jump one, pixels, less their size
static float4 zox_tst_tpu_camera_from;
static float4 zox_tst_tpu_body_from;
static byte zox_tst_tpu_swung[zox_tst_tpu_looks];
static float zox_tst_tpu_camera_turn[zox_tst_tpu_looks];   // the most through the swing, radians
static float zox_tst_tpu_body_turn[zox_tst_tpu_looks];
static float zox_tst_tpu_twist[zox_tst_tpu_looks];

static void zox_tst_tpu_touch(float x, float y, byte down) {
    zox_touch_fake = 1;
    zox_touch_fake_count = down ? 1 : 0;
    zox_touch_fake_fingers[0] = (zox_touch_finger) { 0, x, y };
}

static float zox_tst_tpu_turn(float4 a, float4 b) {
    const float d = fabsf(float4_dot(a, b));
    return 2 * acosf(d > 1 ? 1 : d);
}

#define zox_tst_tpu_next(stage) { zox_tst_tpu_stage = stage; zox_tst_tpu_frames = 0; zox_tst_tpu_at = zox_current_time; return 0; }

byte zox_tst_touch_punch_ready(ecs* world) {
    if (zox_tst_tpu_stage == 0) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_tpu_next(1);
    }
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity skeleton = zox_valid(character) ? get_skeleton(world, character) : 0;
    const entity camera = zox_tst_head_camera(world, skeleton);
    if (!zox_valid(canvas) || !zox_valid(camera)) {
        zox_tst_waiting = "the player's canvas and first person camera";
        return 0;
    }
    zox_tst_tpu_frames++;
    zox_tst_progress(zox_tst_tpu_look * 10 + zox_tst_tpu_stage);
    const double t = zox_current_time - zox_tst_tpu_at;
    if (zox_tst_tpu_stage == 1) {
        zox_tst_waiting = "a tap";
        zox_tst_tpu_touch(0.5f, 0.5f, zox_tst_tpu_frames < 5);
        if (zox_tst_tpu_frames < 20) {
            return 0;
        }
        const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuPlayTouch));
        const entity button = zox_valid(menu) ? zox_tst_find_click(world, menu, &button_event_attack) : 0;
        int2 at;
        if (!button || !zox_tst_ui_pointer_position(world, canvas, button, &at)) {
            zox_tst_waiting = "the attack button";
            return zox_tst_tpu_frames > 300;    // the checks say it's missing
        }
        const int2 size = zox_getv(main_app, WindowSize);
        zox_tst_tpu_button = (float2) { at.x / (float) size.x, 1 - at.y / (float) size.y };
        zox_tst_tpu_found = 1;
        const entity jump = zox_tst_find_click(world, menu, &button_event_jump);
        int2 jump_at;
        if (jump && zox_tst_ui_pointer_position(world, canvas, jump, &jump_at)) {
            zox_tst_tpu_apart = at.y - jump_at.y - zox_getv(button, LayoutSize).y;
        }
        zox_tst_tpu_next(2);
    }
    if (zox_tst_tpu_stage == 2) {
        // looking there, the lean and the last swing's guard settled
        zox_tst_waiting = "the look";
        zox_tst_head_camera_pitch(world, skeleton, zox_tst_tpu_pitches[zox_tst_tpu_look]);
        if (t < 1.5) {
            return 0;
        }
        zox_tst_tpu_camera_from = zox_getv(camera, Rotation3D);
        zox_tst_tpu_body_from = zox_getv(character, Rotation3D);
        zox_tst_tpu_next(3);
    }
    // pressed, the thumb drifting, let go
    zox_tst_waiting = "the swing";
    const float drift = 0.002f * (zox_tst_tpu_frames < 10 ? zox_tst_tpu_frames : 10);
    zox_tst_tpu_touch(zox_tst_tpu_button.x + drift, zox_tst_tpu_button.y + drift, zox_tst_tpu_frames < 12);
    const int look = zox_tst_tpu_look;
    zox_tst_tpu_swung[look] |= zox_getv(skeleton, SwingStart) >= zox_tst_tpu_at && zox_getv(skeleton, SwingKind) == zox_swing_punch;
    zox_tst_tpu_camera_turn[look] = fmaxf(zox_tst_tpu_camera_turn[look],
        zox_tst_tpu_turn(zox_tst_tpu_camera_from, zox_getv(camera, Rotation3D)));
    zox_tst_tpu_body_turn[look] = fmaxf(zox_tst_tpu_body_turn[look],
        zox_tst_tpu_turn(zox_tst_tpu_body_from, zox_getv(character, Rotation3D)));
    zox_tst_tpu_twist[look] = fmaxf(zox_tst_tpu_twist[look], fabsf(zox_getv(skeleton, SpineTwist)));
    if (t < 1.5) {
        return 0;
    }
    if (++zox_tst_tpu_look < zox_tst_tpu_looks) {
        zox_tst_tpu_next(2);
    }
    zox_touch_fake = 0;
    return 1;
}

// a punch each look, whatever its energy
void zox_tst_touch_punch_setup(void) {
    disable_skill_costs = 1;
    zox_tst_level_setup();
}

void zox_tst_touch_punch_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_tpu_apart >= 0, "the attack button is over the jump one by [%i] pixels", -zox_tst_tpu_apart);
    zox_tst_check(zox_tst_tpu_found, "no attack button in the touch ui");
    for (int i = 0; i < zox_tst_tpu_looks; i++) {
        zox_log("[tst] [metric] touch_punch: looking up [%.2f], swung [%i], twisted [%.3f], the camera turned [%.3f], the body [%.3f]",
            zox_tst_tpu_pitches[i], zox_tst_tpu_swung[i], zox_tst_tpu_twist[i], zox_tst_tpu_camera_turn[i], zox_tst_tpu_body_turn[i]);
        zox_tst_check(zox_tst_tpu_swung[i], "looking up [%.2f], the attack button didn't punch", zox_tst_tpu_pitches[i]);
        zox_tst_check(zox_tst_tpu_twist[i] > 0.1f, "looking up [%.2f], the body didn't turn into its punch [%.3f]",
            zox_tst_tpu_pitches[i], zox_tst_tpu_twist[i]);
        zox_tst_check(zox_tst_tpu_camera_turn[i] < 0.02f, "looking up [%.2f], a punch turned the camera [%.3f]",
            zox_tst_tpu_pitches[i], zox_tst_tpu_camera_turn[i]);
        zox_tst_check(zox_tst_tpu_body_turn[i] < 0.02f, "looking up [%.2f], a punch turned the character [%.3f]",
            zox_tst_tpu_pitches[i], zox_tst_tpu_body_turn[i]);
    }
}
