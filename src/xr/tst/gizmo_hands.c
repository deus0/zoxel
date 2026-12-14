// tst: xr_gizmo_hands, the debug hands (fun/gizmo.c) on the start menu, no body: a gizmo a device, then none in play
//  - virtual controllers (the pipe's mode controllers): each side a controller's lines (5)
//  - virtual hands (mode hands): each side a hand's (15), the index straight; pinched (RT: XrFingers' index closed)
//    the index's tip curls in toward the wrist, the middle stays out
//  - in a game, the body on: no gizmo lines
//  - run: bash bsh/tst.sh xr_gizmo_hands
int zox_tst_xr_gizmo_frames = 0;
byte zox_tst_xr_gizmo_stage = 0;
byte zox_tst_xr_gizmo_shown[3][2];          // lines shown each side: controllers, hands, in play
float zox_tst_xr_gizmo_index[2];            // the index tip off the wrist: open, pinched
float zox_tst_xr_gizmo_middle[2];           // the middle's
float zox_tst_xr_gizmo_pinch = 0;           // the right device's XrFingers index, pinched

static byte zox_tst_xr_gizmo_count(ecs* world, byte hand) {
    byte count = 0;
    for (byte k = 0; k < xr_gizmo_lines; k++) {
        const float6 l = zox_valid(xr_gizmos[hand][k]) ? zox_getv(xr_gizmos[hand][k], LineData3D) : (float6) { 0 };
        count += float3_distance((float3) { l.x, l.y, l.z }, (float3) { l.w, l.u, l.v }) > 0.001f;
    }
    return count;
}

// a finger's tip (its second segment's end, fun/gizmo.c's order: per finger its palm line then two) off the wrist
static float zox_tst_xr_gizmo_tip(ecs* world, byte hand, byte finger) {
    const float6 wrist = zox_getv(xr_gizmos[hand][0], LineData3D);
    const float6 tip = zox_getv(xr_gizmos[hand][finger * 3 + 2], LineData3D);
    return float3_distance((float3) { wrist.x, wrist.y, wrist.z }, (float3) { tip.w, tip.u, tip.v });
}

static void zox_tst_xr_gizmo_next(void) {
    zox_tst_xr_gizmo_stage++;
    zox_tst_xr_gizmo_frames = 0;
}

byte zox_tst_xr_gizmo_hands_ready(ecs* world) {
    if (!zox_valid(xr_camera) || !zox_valid(zox_players[0])) {
        zox_tst_waiting = "the xr camera";
        return 0;
    }
    const int f = ++zox_tst_xr_gizmo_frames;
    zox_tst_progress(zox_tst_xr_gizmo_stage * 1000 + f);
    const byte s = zox_tst_xr_gizmo_stage;
    if (s < 3) {
        zox_tst_waiting = s ? "the virtual hands' gizmos" : "the virtual controllers' gizmos";
        xr_script_hands = s > 0;
        xr_script_buttons[zox_btn_rt] = s == 2;
        if (f == 30) {
            for (byte h = 0; h < 2 && s < 2; h++) {
                zox_tst_xr_gizmo_shown[s][h] = zox_tst_xr_gizmo_count(world, h);
            }
            if (s) {
                zox_tst_xr_gizmo_index[s - 1] = zox_tst_xr_gizmo_tip(world, xr_hand_right, 1);
                zox_tst_xr_gizmo_middle[s - 1] = zox_tst_xr_gizmo_tip(world, xr_hand_right, 2);
                zox_tst_xr_gizmo_pinch = zox_getv(xr_controllers[xr_hand_right], XrFingers).y;
            }
            zox_tst_xr_gizmo_next();
            if (zox_tst_xr_gizmo_stage == 3) {
                xr_script_hands = 0;
                xr_script_buttons[zox_btn_rt] = 0;
            }
        }
        return 0;
    }
    if (zox_tst_xr_play_stage < 3 || !xr_body_head(world, xr_camera)) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    zox_tst_waiting = "the gizmos hidden with a body";
    static int bodied = 0;
    if (++bodied < 30) {
        return 0;
    }
    for (byte h = 0; h < 2; h++) {
        zox_tst_xr_gizmo_shown[2][h] = zox_tst_xr_gizmo_count(world, h);
    }
    return 1;
}

void zox_tst_xr_gizmo_hands_check(ecs* world) {
    (void) world;
    const char* ways[3] = { "controllers", "hands", "play" };
    const byte expect[3] = { 5, xr_gizmo_lines, 0 };
    for (byte w = 0; w < 3; w++) {
        for (byte h = 0; h < 2; h++) {
            zox_tst_check(zox_tst_xr_gizmo_shown[w][h] == expect[w], "[%s] side [%i] showed [%i] gizmo lines, not [%i]",
                ways[w], h, zox_tst_xr_gizmo_shown[w][h], expect[w]);
        }
    }
    zox_log("[tst] xr_gizmo_hands: index tip [%.3f] then [%.3f] pinched (XrFingers [%.2f]), middle [%.3f] then [%.3f]",
        zox_tst_xr_gizmo_index[0], zox_tst_xr_gizmo_index[1], zox_tst_xr_gizmo_pinch, zox_tst_xr_gizmo_middle[0],
        zox_tst_xr_gizmo_middle[1]);
    zox_tst_check(zox_tst_xr_gizmo_pinch > 0.99f, "a pinch didn't close the index (XrFingers [%.2f])", zox_tst_xr_gizmo_pinch);
    zox_tst_check(zox_tst_xr_gizmo_index[1] < zox_tst_xr_gizmo_index[0] * 0.8f, "the gizmo's index didn't curl in");
    zox_tst_check(fabsf(zox_tst_xr_gizmo_middle[1] - zox_tst_xr_gizmo_middle[0]) < 0.001f, "the gizmo's middle moved");
}

void zox_tsts_xr_gizmo_hands(ecs* world) {
    zox_tst_add("xr_gizmo_hands", zox_tst_xr_gizmo_hands_ready, zox_tst_xr_gizmo_hands_check, 120);
    zox_tst_set_setup("xr_gizmo_hands", zox_tst_xr_sim_setup, 1);
}
