// tst: xr_hand_axes, the body's hands turned as the controllers' grips (fun/hands.c, bones/ik's hand turn)
//  - on the body fixture, both hands scripted (the control pipe's `hand`, `aim`: the grip and aim both), open,
//    held ahead, down, sideways and rolled
//  - each way, each hand's fingers (the wrist to the middle finger's tip, xr_hand_axes) along its grip's -y (OpenXR's
//    grip: -z along the handle, pinky to thumb, the fingers wrapped round it)
//    and its palm facing its grip's palm side (OpenXR's: the right's -x, the left's +x), both within
//    zox_tst_xr_hand_axes_off degrees
//  - run: bash bsh/tst.sh xr_hand_axes
#define xr_tst_hand_axes_ways 4
#define zox_tst_xr_hand_axes_off 15.0f
#define zox_tst_xr_hand_axes_frames 60
const char* zox_tst_xr_hand_axes_names[xr_tst_hand_axes_ways] = { "ahead", "down", "sideways", "rolled" };
// pitch, yaw, roll (degrees, xr_script_point_euler's)
const float3 zox_tst_xr_hand_axes_ways[xr_tst_hand_axes_ways] = { { 0, 0, 0 }, { -60, 0, 0 }, { 0, 70, 0 }, { 0, 0, 80 } };
float zox_tst_xr_hand_axes_fingers[xr_tst_hand_axes_ways][2];
float zox_tst_xr_hand_axes_palms[xr_tst_hand_axes_ways][2];
int zox_tst_xr_hand_axes_frame = 0;

static float zox_tst_degrees_apart(float3 a, float3 b) {
    return acosf(float_max(-1, float_min(1, float3_dot(float3_normalize(a), float3_normalize(b))))) * 180 / (float) M_PI;
}

static void zox_tst_xr_hand_axes_measure(ecs* world, byte way) {
    for (byte hand = 0; hand < 2; hand++) {
        float3 position, fingers, palm;
        float4 grip;
        const entity bone = xr_hands_bone(world, hand);
        zox_tst_xr_hand_axes_fingers[way][hand] = zox_tst_xr_hand_axes_palms[way][hand] = 180;
        if (!bone || !xr_hands_grip_world(world, hand, &position, &grip) ||
            !xr_hand_axes(world, bone, hand == xr_hand_right, &fingers, &palm)) {
            continue;
        }
        const float3 palm_side = { hand == xr_hand_right ? -1 : 1, 0, 0 };
        zox_tst_xr_hand_axes_fingers[way][hand] = zox_tst_degrees_apart(fingers, float4_rotate_float3(grip, (float3) { 0, -1, 0 }));
        zox_tst_xr_hand_axes_palms[way][hand] = zox_tst_degrees_apart(palm, float4_rotate_float3(grip, palm_side));
    }
}

byte zox_tst_xr_hand_axes_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    if (!zox_valid(xr_body_character(world)) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_hand_axes_frame;
    const int way = f / zox_tst_xr_hand_axes_frames;
    zox_tst_progress(f);
    zox_tst_waiting = "each hand turned each way";
    if (way >= xr_tst_hand_axes_ways) {
        for (byte hand = 0; hand < 2; hand++) {
            xr_script_point_on[hand] = xr_script_fingers_on[hand] = 0;
        }
        return 1;
    }
    for (byte hand = 0; hand < 2; hand++) {
        xr_script_point_on[hand] = xr_script_fingers_on[hand] = 1;
        memset(xr_script_fingers[hand], 0, sizeof(xr_script_fingers[hand]));
        xr_script_point_place[hand] = (float3) { hand == xr_hand_right ? 0.18f : -0.18f, -0.2f, -0.35f };
        xr_script_point_euler[hand] = float3_scale(zox_tst_xr_hand_axes_ways[way], (float) M_PI / 180);
    }
    if (f % zox_tst_xr_hand_axes_frames == zox_tst_xr_hand_axes_frames - 1) {
        zox_tst_xr_hand_axes_measure(world, way);
    }
    return 0;
}

void zox_tst_xr_hand_axes_check(ecs* world) {
    (void) world;
    for (byte i = 0; i < xr_tst_hand_axes_ways; i++) {
        for (byte hand = 0; hand < 2; hand++) {
            const char* side = hand == xr_hand_right ? "right" : "left";
            const float fingers = zox_tst_xr_hand_axes_fingers[i][hand], palm = zox_tst_xr_hand_axes_palms[i][hand];
            zox_log("[tst] xr_hand_axes: [%s] the %s hand's fingers off its grip's -y [%.1f] degrees, its palm off its palm side [%.1f]",
                zox_tst_xr_hand_axes_names[i], side, fingers, palm);
            zox_tst_check(fingers < zox_tst_xr_hand_axes_off, "[%s] the %s hand's fingers [%.1f] degrees off its grip's -y",
                zox_tst_xr_hand_axes_names[i], side, fingers);
            zox_tst_check(palm < zox_tst_xr_hand_axes_off, "[%s] the %s hand's palm [%.1f] degrees off its grip's palm side",
                zox_tst_xr_hand_axes_names[i], side, palm);
        }
    }
}

void zox_tsts_xr_hand_axes(ecs* world) {
    zox_tst_add("xr_hand_axes", zox_tst_xr_hand_axes_ready, zox_tst_xr_hand_axes_check, 120);
    zox_tst_set_setup("xr_hand_axes", zox_tst_xr_stick_setup, 1);
}
