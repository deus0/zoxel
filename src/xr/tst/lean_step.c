// tst: xr_lean_step, leaning in place leans the body, its feet planted; past a lean's reach it steps, both feet
//  (fun/body.c xr_lean_step_reach, bones/ik sys/feet.c): on the XR body fixture
//  - the head leant forward, then aside, within the reach (0.9 of it, the neck level: past the spine's, the hips take
//    the rest): the body and both feet don't move (they crept after it, a foot at a time)
//  - the head leant forward past it (1.5 of it): the body steps under it, both feet step and settle (none stepping)
//  - run: bash bsh/tst.sh xr_lean_step
int zox_tst_xr_lean_step_frames = 0;
float zox_tst_xr_lean_step_reach = 0;           // the neck's reach across the ground before a step (metres, scaled)
float3 zox_tst_xr_lean_step_feet[2];
float3 zox_tst_xr_lean_step_from;
float zox_tst_xr_lean_step_body[2] = { -1, -1 };    // the body moved leaning forward, aside (within the reach)
float zox_tst_xr_lean_step_foot[2] = { -1, -1 };    // the feet moved (the most), leaning forward, aside
float zox_tst_xr_lean_step_moved = -1;          // past it: the body moved
float zox_tst_xr_lean_step_steps[2] = { -1, -1 };   // past it: each foot moved
byte zox_tst_xr_lean_step_settled = 0;          // past it: no foot stepping or queued after

// the spine's reach across the ground (xr_lean_step_reach of its line, hips to neck), metres in the room
static float zox_tst_xr_lean_step_reach_get(ecs* world, entity character) {
    spine_bones spine;
    const entity skeleton = get_skeleton(world, character);
    if (!zox_valid(skeleton) || !spine_bones_find(world, skeleton, &spine) || !zox_has(spine.head, RestPosition3D)) {
        return 0;
    }
    const float3 line = float3_sub(zox_getv(spine.head, RestPosition3D), zox_getv(spine.hips, LocalPosition3D));
    return xr_lean_step_reach * float3_length(line) / xr_body_scale(world, character);
}

// the most either foot moved from where it was
static float zox_tst_xr_lean_step_feet_moved(ecs* world, entity character, float* each) {
    float3 feet[2];
    if (!zox_tst_xr_body_feet_get(world, character, feet)) {
        return 99;
    }
    for (byte i = 0; each && i < 2; i++) {
        each[i] = zox_tst_xr_body_across(feet[i], zox_tst_xr_lean_step_feet[i]);
    }
    return float_max(zox_tst_xr_body_across(feet[0], zox_tst_xr_lean_step_feet[0]),
        zox_tst_xr_body_across(feet[1], zox_tst_xr_lean_step_feet[1]));
}

// whether every foot's planted: none stepping or queued to
static byte zox_tst_xr_lean_step_planted(ecs* world, entity character) {
    const BoneLinks* bones = zox_get(get_skeleton(world, character), BoneLinks);
    for (int i = 0; bones && i < bones->length; i++) {
        if (zox_valid(bones->value[i]) && zox_has(bones->value[i], FootStep) && zox_getv(bones->value[i], FootStep) != 0) {
            return 0;
        }
    }
    return 1;
}

byte zox_tst_xr_lean_step_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_lean_step_frames;
    zox_tst_progress(f);
    zox_tst_waiting = "leaning";
    if (f == 60) {
        zox_tst_xr_lean_step_reach = zox_tst_xr_lean_step_reach_get(world, character);
        zox_tst_xr_lean_step_from = zox_getv(character, Position3D);
        zox_tst_xr_body_feet_get(world, character, zox_tst_xr_lean_step_feet);
    }
    const float within = 0.9f * zox_tst_xr_lean_step_reach;
    const float t = f < 60 ? 0 : float_min(1, ((f - 60) % 60) / 20.0f);    // each lean eased in over 20 frames
    if (f >= 60 && f < 120) {
        xr_sim_script_head_position = (float3) { 0, 0, -within * t };   // forward (the room's -z)
    } else if (f >= 120 && f < 180) {
        xr_sim_script_head_position = (float3) { within * t, 0, 0 };    // aside
    } else if (f >= 180 && f < 240) {
        xr_sim_script_head_position = float3_zero;
    } else if (f >= 240) {
        xr_sim_script_head_position = (float3) { 0, 0, -1.5f * zox_tst_xr_lean_step_reach };
    }
    if (f == 119 || f == 179) {
        const byte i = f == 179;
        zox_tst_xr_lean_step_body[i] = zox_tst_xr_body_across(zox_getv(character, Position3D), zox_tst_xr_lean_step_from);
        zox_tst_xr_lean_step_foot[i] = zox_tst_xr_lean_step_feet_moved(world, character, NULL);
    }
    if (f == 239) {
        zox_tst_xr_lean_step_from = zox_getv(character, Position3D);
        zox_tst_xr_body_feet_get(world, character, zox_tst_xr_lean_step_feet);
    }
    // past it: measured once the feet have settled (their steps take time, not frames), at most 600 frames on
    if (f >= 400 && (zox_tst_xr_lean_step_planted(world, character) || f >= 1000)) {
        zox_tst_xr_lean_step_moved = zox_tst_xr_body_across(zox_getv(character, Position3D), zox_tst_xr_lean_step_from);
        zox_tst_xr_lean_step_feet_moved(world, character, zox_tst_xr_lean_step_steps);
        zox_tst_xr_lean_step_settled = zox_tst_xr_lean_step_planted(world, character);
        xr_sim_script_head_position = float3_zero;
        return 1;
    }
    return 0;
}

void zox_tst_xr_lean_step_check(ecs* world) {
    const float reach = zox_tst_xr_lean_step_reach;
    zox_log("[tst] xr_lean_step: reach [%.3f], leant forward the body moved [%.4f] the feet [%.4f], aside [%.4f] [%.4f]",
        reach, zox_tst_xr_lean_step_body[0], zox_tst_xr_lean_step_foot[0], zox_tst_xr_lean_step_body[1], zox_tst_xr_lean_step_foot[1]);
    zox_log("[tst] xr_lean_step: past it the body moved [%.3f], the feet [%.3f] [%.3f], settled [%i]", zox_tst_xr_lean_step_moved,
        zox_tst_xr_lean_step_steps[0], zox_tst_xr_lean_step_steps[1], zox_tst_xr_lean_step_settled);
    zox_tst_check(reach > 0.2f, "no spine's reach [%f]", reach);
    for (byte i = 0; i < 2; i++) {
        const char* way = i ? "aside" : "forward";
        zox_tst_check(zox_tst_xr_lean_step_body[i] >= 0 && zox_tst_xr_lean_step_body[i] < 0.01f, "leant %s within reach the body moved [%f]", way, zox_tst_xr_lean_step_body[i]);
        zox_tst_check(zox_tst_xr_lean_step_foot[i] >= 0 && zox_tst_xr_lean_step_foot[i] < 0.01f, "leant %s within reach a foot moved [%f]", way, zox_tst_xr_lean_step_foot[i]);
    }
    const float stepped = zox_tst_xr_lean_step_moved / xr_body_scale(world, xr_body_character(world));    // in the room's metres
    zox_tst_check(stepped > reach, "past the reach the body stepped [%f], short of it [%f]", stepped, reach);
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_xr_lean_step_steps[i] > 0.5f * zox_tst_xr_lean_step_moved, "past the reach foot [%i] moved [%f] of the body's [%f]",
            i, zox_tst_xr_lean_step_steps[i], zox_tst_xr_lean_step_moved);
    }
    zox_tst_check(zox_tst_xr_lean_step_settled, "past the reach the feet didn't settle");
}

void zox_tsts_xr_lean_step(ecs* world) {
    zox_tst_add("xr_lean_step", zox_tst_xr_lean_step_ready, zox_tst_xr_lean_step_check, 120);
    zox_tst_set_setup("xr_lean_step", zox_tst_xr_stick_setup, 1);
}
