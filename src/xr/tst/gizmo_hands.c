// tst: xr_gizmo_hands, the debug hands (fun/gizmo.c) on the start menu, no body: a gizmo a device, then none in play
//  - virtual controllers (the pipe's mode controllers): each side a controller's lines (5)
//  - virtual hands (mode hands), held ahead palms down: each side a hand's joints (the simulator's, fun/joints.c)
//    drawn a line a bone and across the knuckles (25), each line on its two joints in the roam's frame; open,
//    pinched (RT: XrFingers' index closed: the index's tip curls in toward the wrist, the middle stays out) and the
//    hands moved (the lines go with their joints)
//  - in play on the huds fixture, the body on: no gizmo lines
//  - eye shots of each way once the boot's fade is done: tst/xr/xr_eyes/gizmo_controllers, gizmo_hands, gizmo_pinch,
//    gizmo_moved
//  - run: bash bsh/tst.sh xr_gizmo_hands
#define zox_tst_xr_gizmo_ways 5
byte zox_tst_xr_gizmo_stage = 0;
byte zox_tst_xr_gizmo_shot = 0;                         // its eye shot asked for
byte zox_tst_xr_gizmo_shown[zox_tst_xr_gizmo_ways][2];  // lines shown each side: controllers, hands, pinched, moved, play
float zox_tst_xr_gizmo_off[zox_tst_xr_gizmo_ways];      // the lines' furthest end off their joints, either side
float zox_tst_xr_gizmo_index[2];                        // the index tip off the wrist: open, pinched
float zox_tst_xr_gizmo_middle[2];                       // the middle's
float zox_tst_xr_gizmo_pinch = 0;                       // the right device's XrFingers index, pinched
float3 zox_tst_xr_gizmo_wrist[2];                       // the right wrist in the world: pinched, moved
float zox_tst_xr_gizmo_moved = 0;                       // the right wrist's room place moved by, in the world
const char* zox_tst_xr_gizmo_names[zox_tst_xr_gizmo_ways] = { "controllers", "hands", "pinch", "moved", "play" };

static byte zox_tst_xr_gizmo_count(ecs* world, byte hand) {
    byte count = 0;
    for (byte k = 0; k < xr_gizmo_lines; k++) {
        const float6 l = zox_valid(xr_gizmos[hand][k]) ? zox_getv(xr_gizmos[hand][k], LineData3D) : (float6) { 0 };
        count += float3_distance((float3) { l.x, l.y, l.z }, (float3) { l.w, l.u, l.v }) > 0.001f;
    }
    return count;
}

// a joint in the world as the gizmo has it: the end of its bone's line (the wrist: a line's start)
static float3 zox_tst_xr_gizmo_joint(ecs* world, byte hand, byte joint) {
    for (byte k = 0; k < xr_gizmo_lines; k++) {
        byte a, b;
        xr_gizmo_bone(k, &a, &b);
        const float6 l = zox_getv(xr_gizmos[hand][k], LineData3D);
        if (b == joint) {
            return (float3) { l.w, l.u, l.v };
        } else if (a == joint) {
            return (float3) { l.x, l.y, l.z };
        }
    }
    return float3_zero;
}

// the furthest a hand's line ends are off the simulator's joints, put in the frame (metres; 1 with no joints)
static float zox_tst_xr_gizmo_follow(ecs* world, byte hand) {
    xr_hand_joints joints;
    if (!xr_sim_runtime.joints(world, hand, &joints)) {
        return 1;
    }
    xr_body_frame frame;
    xr_controller_frame(world, &frame);
    float worst = 0;
    for (byte k = 0; k < xr_gizmo_lines; k++) {
        byte a, b;
        xr_gizmo_bone(k, &a, &b);
        const float6 l = zox_getv(xr_gizmos[hand][k], LineData3D);
        worst = float_max(worst, float3_distance((float3) { l.x, l.y, l.z }, xr_body_frame_point(frame, joints.position[a])));
        worst = float_max(worst, float3_distance((float3) { l.w, l.u, l.v }, xr_body_frame_point(frame, joints.position[b])));
    }
    return worst;
}

// a way's inputs: the devices held ahead in view (the script's points), the hands virtual from the second, palms down,
//  pinched (RT) in the third, moved in the fourth; the fifth all let go
static void zox_tst_xr_gizmo_inputs(byte s) {
    xr_script_hands = s >= 1 && s <= 3;
    xr_script_buttons[zox_btn_rt] = s == 2 || s == 3;
    for (byte h = 0; h < 2; h++) {
        const float side = h == xr_hand_right ? 1 : -1;
        xr_script_point_on[h] = s < 4;
        xr_script_point_place[h] = s == 3 ? (float3) { side * 0.1f, -0.1f, -0.3f } : (float3) { side * 0.15f, -0.2f, -0.35f };
        xr_script_point_euler[h] = (float3) { 0, 0, s ? side * (float) M_PI / 2 : 0 };
    }
}

// a way's state reached: the start menu up (the boot's fade done, for the shots), its lines up (the hands' on their
//  joints), its fingers set
static byte zox_tst_xr_gizmo_settled(ecs* world, byte s) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity overlay = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(CanvasOverlay)) : 0;
    const byte menu = zox_valid(zox_get_link(world, zox_players[0], MenuStart)) ||
        zox_valid(zox_get_child_by_id(world, canvas, zox_id(MenuMain)));
    if (!menu ||
        (zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, Alpha) > 0.01f)) {
        return 0;
    }
    const float pinch = zox_getv(xr_controllers[xr_hand_right], XrFingers).y;
    if ((s == 2 || s == 3) != (pinch > 0.99f)) {
        return 0;
    }
    for (byte h = 0; h < 2; h++) {
        if (zox_tst_xr_gizmo_count(world, h) != (s ? xr_gizmo_lines : 5) ||
            (s && zox_tst_xr_gizmo_follow(world, h) > 0.001f)) {
            return 0;
        }
    }
    return 1;
}

// a way's results, read once it's settled
static void zox_tst_xr_gizmo_read(ecs* world, byte s) {
    for (byte h = 0; h < 2; h++) {
        zox_tst_xr_gizmo_shown[s][h] = zox_tst_xr_gizmo_count(world, h);
        if (s) {
            zox_tst_xr_gizmo_off[s] = float_max(zox_tst_xr_gizmo_off[s], zox_tst_xr_gizmo_follow(world, h));
        }
    }
    if (s == 0) {
        return;
    }
    const float3 wrist = zox_tst_xr_gizmo_joint(world, xr_hand_right, xr_joint_wrist);
    if (s <= 2) {
        zox_tst_xr_gizmo_index[s - 1] = float3_distance(wrist, zox_tst_xr_gizmo_joint(world, xr_hand_right, 10));
        zox_tst_xr_gizmo_middle[s - 1] = float3_distance(wrist, zox_tst_xr_gizmo_joint(world, xr_hand_right, 15));
    }
    if (s == 2) {
        zox_tst_xr_gizmo_pinch = zox_getv(xr_controllers[xr_hand_right], XrFingers).y;
    }
    if (s >= 2) {
        zox_tst_xr_gizmo_wrist[s - 2] = wrist;
    }
}

byte zox_tst_xr_gizmo_hands_ready(ecs* world) {
    if (!zox_valid(xr_camera) || !zox_valid(zox_players[0]) || !zox_valid(xr_controllers[xr_hand_right])) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    const byte s = zox_tst_xr_gizmo_stage;
    zox_tst_progress(s * 2 + zox_tst_xr_gizmo_shot);
    if (s < 4) {
        zox_tst_waiting = s == 0 ? "the start menu, the virtual controllers' gizmos" : s == 3 ?
            "the moved hands' lines on their joints" : "the virtual hands' lines on their joints";
        zox_tst_xr_gizmo_inputs(s);
        if (!zox_tst_xr_gizmo_shot) {
            if (!zox_tst_xr_gizmo_settled(world, s)) {
                return 0;
            }
            zox_tst_xr_gizmo_read(world, s);
            rendering = 1;
            char name[32];
            snprintf(name, sizeof(name), "gizmo_%s", zox_tst_xr_gizmo_names[s]);
            zox_tst_xr_eyes_screenshot(name);
            zox_tst_xr_gizmo_shot = 1;
            return 0;
        }
        zox_tst_waiting = "the gizmo's eye shot";
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_xr_gizmo_shot = 0;
        zox_tst_xr_gizmo_stage++;
        if (zox_tst_xr_gizmo_stage == 4) {
            zox_tst_xr_gizmo_inputs(0);
        }
        return 0;
    }
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the gizmos hidden with a body";
    if (zox_tst_xr_gizmo_count(world, 0) || zox_tst_xr_gizmo_count(world, 1)) {
        return 0;
    }
    zox_tst_xr_gizmo_read(world, 4);
    return 1;
}

void zox_tst_xr_gizmo_hands_check(ecs* world) {
    (void) world;
    const byte expect[zox_tst_xr_gizmo_ways] = { 5, xr_gizmo_lines, xr_gizmo_lines, xr_gizmo_lines, 0 };
    for (byte w = 0; w < zox_tst_xr_gizmo_ways; w++) {
        for (byte h = 0; h < 2; h++) {
            zox_tst_check(zox_tst_xr_gizmo_shown[w][h] == expect[w], "[%s] side [%i] showed [%i] gizmo lines, not [%i]",
                zox_tst_xr_gizmo_names[w], h, zox_tst_xr_gizmo_shown[w][h], expect[w]);
        }
        if (w >= 1 && w <= 3) {
            zox_tst_check(zox_tst_xr_gizmo_off[w] < 0.001f, "[%s] a hand's line [%.4f]m off its joints, wants under 0.001",
                zox_tst_xr_gizmo_names[w], zox_tst_xr_gizmo_off[w]);
        }
    }
    zox_tst_xr_gizmo_moved = float3_distance(zox_tst_xr_gizmo_wrist[0], zox_tst_xr_gizmo_wrist[1]);
    zox_log("[tst] xr_gizmo_hands: index tip [%.3f] then [%.3f] pinched (XrFingers [%.2f]), middle [%.3f] then [%.3f], "
        "the wrist moved [%.3f]", zox_tst_xr_gizmo_index[0], zox_tst_xr_gizmo_index[1], zox_tst_xr_gizmo_pinch,
        zox_tst_xr_gizmo_middle[0], zox_tst_xr_gizmo_middle[1], zox_tst_xr_gizmo_moved);
    zox_tst_check(zox_tst_xr_gizmo_pinch > 0.99f, "a pinch didn't close the index (XrFingers [%.2f])", zox_tst_xr_gizmo_pinch);
    zox_tst_check(zox_tst_xr_gizmo_index[1] < zox_tst_xr_gizmo_index[0] * 0.8f,
        "the gizmo's index tip [%.3f] off the wrist pinched, wants under 0.8 of open's [%.3f]",
        zox_tst_xr_gizmo_index[1], zox_tst_xr_gizmo_index[0]);
    zox_tst_check(fabsf(zox_tst_xr_gizmo_middle[1] - zox_tst_xr_gizmo_middle[0]) < 0.001f,
        "the gizmo's middle tip moved off the wrist, [%.3f] to [%.3f]", zox_tst_xr_gizmo_middle[0], zox_tst_xr_gizmo_middle[1]);
    zox_tst_check(zox_tst_xr_gizmo_moved > 0.05f, "the hand moved but its wrist's line only [%.3f]m, wants over 0.05",
        zox_tst_xr_gizmo_moved);
}

void zox_tsts_xr_gizmo_hands(ecs* world) {
    zox_tst_add("xr_gizmo_hands", zox_tst_xr_gizmo_hands_ready, zox_tst_xr_gizmo_hands_check, 120);
    zox_tst_set_setup("xr_gizmo_hands", zox_tst_xr_stick_setup, 1);
}
