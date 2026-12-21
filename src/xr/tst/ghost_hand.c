// tst: xr_ghost_hand, a faint copy of the hand at the controller where the body's can't reach it (fun/ghost.c)
//  - on the body fixture, the right hand held within its reach: no ghost
//  - held at twice a real arm ahead (0.6m of a 1.7m player): the ghost shows, its palm on the controller
//  - its right arm removed (its upper arm's slot emptied, the body rebuilt), held before the eyes: the ghost at full
//  - shots each way (ghost_near, ghost_far, ghost_armless)
//  - run: bash bsh/tst.sh xr_ghost_hand
#define zox_tst_xr_ghost_near 0.02f     // world units (4cm): the ghost's palm off the controller
#define zox_tst_xr_ghost_hold 60        // frames a way's held
float zox_tst_xr_ghost_alpha[3];        // the palm's alpha each way (0 hidden)
float zox_tst_xr_ghost_off[3];          // its palm off the controller
int zox_tst_xr_ghost_frames = 0;

static float zox_tst_xr_ghost_seen(ecs* world) {
    const entity palm = xr_ghosts[xr_hand_right][0];
    return zox_valid(palm) && !zox_getv(palm, Invisible) ? zox_getv(palm, Alpha) : 0;
}

// the right hand's upper arm taken off (its hand's slot's grandparent: its forearm and hand go with it), the body rebuilt
static byte zox_tst_xr_ghost_remove_arm(ecs* world, entity character, byte hand) {
    const entity shoulder = xr_hands_shoulder(world, get_skeleton(world, character), hand);
    ik_arm arm;
    if (!zox_valid(shoulder) || !ik_arm_find(world, shoulder, &arm)) {
        return 0;
    }
    const entity hand_slot = zox_getv(arm.bones[arm.length - 1], BoneSlot);
    const entity slot = zox_get_parent(world, zox_get_parent(world, hand_slot));
    if (!zox_valid(slot) || zox_getv(slot, SlotType) != zox_slot_rbicep && zox_getv(slot, SlotType) != zox_slot_lbicep) {
        return 0;
    }
    zox_set_link(world, slot, DataLink, 0);
    zox_setv(character, BodyDirty, zox_generate_body_start);
    return 1;
}

byte zox_tst_xr_ghost_hand_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = zox_tst_xr_ghost_frames;
    const int way = f / zox_tst_xr_ghost_hold;
    if (way == 2 && f % zox_tst_xr_ghost_hold == 0 && zox_getv(character, BodyDirty)) {
        zox_tst_waiting = "the body rebuilt without its right arm";
        return 0;
    }
    rendering = 1;  // its shots (the fixture turns it off)
    zox_tst_xr_ghost_frames++;
    zox_tst_progress(f);
    zox_tst_waiting = "the hand held near, far, then armless";
    if (way == 3) {
        xr_sim_script_hands_on = 0;
        return 1;
    }
    const float player = xr_player_height / 1.7f;
    const float3 shoulder = float3_scale((float3) { 0.19f, -0.2f, 0.08f }, player);
    xr_sim_script_hands_on = 1;
    xr_sim_script_hands[0] = float3_scale((float3) { -0.3f, -0.6f, -0.2f }, player);
    xr_sim_script_hands[1] = way == 2 ? (float3) { 0.04f, -0.12f, -0.3f } :     // armless: before the eyes, seen
        float3_add(shoulder, (float3) { 0, 0, -(way == 1 ? 2 : 0.7f) * 0.6f * player });
    if (f % zox_tst_xr_ghost_hold == zox_tst_xr_ghost_hold - 1) {
        const entity device = xr_controllers[xr_hand_right];
        zox_tst_xr_eyes_screenshot(way == 1 ? "ghost_far" : way == 2 ? "ghost_armless" : "ghost_near");
        zox_tst_xr_ghost_alpha[way] = zox_tst_xr_ghost_seen(world);
        zox_tst_xr_ghost_off[way] = zox_valid(device) ?
            float3_distance(zox_getv(xr_ghosts[xr_hand_right][0], Position3D), zox_getv(device, Position3D)) : 99;
        if (way == 1 && !zox_tst_xr_ghost_remove_arm(world, character, xr_hand_right)) {
            zox_tst_check(0, "the body has no right bicep to remove");
            return 1;
        }
    }
    return 0;
}

void zox_tst_xr_ghost_hand_check(ecs* world) {
    (void) world;
    const char* names[3] = { "near", "far", "armless" };
    for (int i = 0; i < 3; i++) {
        zox_log("[tst] xr_ghost_hand: [%s] the ghost's alpha [%.3f], off the controller [%.4f]", names[i],
            zox_tst_xr_ghost_alpha[i], zox_tst_xr_ghost_off[i]);
    }
    zox_tst_check(zox_tst_xr_ghost_alpha[0] == 0, "within reach a ghost shows [%.3f]", zox_tst_xr_ghost_alpha[0]);
    zox_tst_check(zox_tst_xr_ghost_alpha[1] > 0, "past reach no ghost shows");
    zox_tst_check(zox_tst_xr_ghost_alpha[2] == xr_ghost_alpha, "armless the ghost's at [%.3f], not full",
        zox_tst_xr_ghost_alpha[2]);
    for (int i = 1; i < 3; i++) {
        zox_tst_check(zox_tst_xr_ghost_off[i] < zox_tst_xr_ghost_near, "[%s] the ghost's palm off the controller [%.4f]",
            names[i], zox_tst_xr_ghost_off[i]);
    }
}

void zox_tsts_xr_ghost_hand(ecs* world) {
    zox_tst_add("xr_ghost_hand", zox_tst_xr_ghost_hand_ready, zox_tst_xr_ghost_hand_check, 120);
    zox_tst_set_setup("xr_ghost_hand", zox_tst_xr_stick_setup, 1);
}
