// tst: xr_wrist_stats, the stat bars pane on the right wrist (fun/wrist.c), in a game on the simulator
//  - the right hand held in two places: the pane over its hand bone's joint each time, facing the view, moved with it
//    (rays pass through it: RayThrough, in the right ray's way to the action bar)
//  - its bars' levels the stats' (value over max)
//  - the right arm removed (the body rebuilt): the pane follows the head, at the view's top left
//  - run: bash bsh/tst.sh xr_wrist_stats
#define zox_tst_xr_wrist_hold 60
int zox_tst_xr_wrist_frames = 0;
byte zox_tst_xr_wrist_on[2];            // each hold: the pane over the wrist, facing the view, unfollowed
float3 zox_tst_xr_wrist_pane[2];        // the pane each hold
byte zox_tst_xr_wrist_bars = 0;         // bars checked
byte zox_tst_xr_wrist_wrong = 0;        // bars off their stat
byte zox_tst_xr_wrist_top_left = 0;     // armless: following the head, to its left and up

static entity zox_tst_xr_wrist_pane_get(ecs* world) {
    return zox_get_child_by_id(world, zox_get_link(world, zox_players[0], CanvasLink), zox_id(StatBars));
}

static byte zox_tst_xr_wrist_placed(ecs* world, entity pane) {
    const entity bone = xr_hands_bone(world, xr_hand_right);
    if (!zox_valid(bone) || zox_is_linked_any(world, pane, FollowTargetLink)) {
        return 0;
    }
    const float3 at = zox_getv(pane, Position3D);
    const float3 lift = { 0, xr_wrist_lift * xr_body_scale(world, xr_body_character(world)), 0 };
    const float facing = fabsf(float4_dot(zox_getv(pane, Rotation3D), quaternion_without_roll(zox_getv(xr_camera, Rotation3D))));
    const float off = float3_distance(at, float3_add(zox_getv(bone, Position3D), lift));
    zox_log("[tst] xr_wrist_stats: the pane off the wrist [%.3f], facing the view [%.4f]", off, facing);
    return off < 0.01f && facing > 0.999f && zox_has(pane, RayThrough);   // the hand's ray passes it
}

// each bar's level against its stat's value over its max
static void zox_tst_xr_wrist_levels(ecs* world, entity e) {
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            const entity stat = zox_has(child, Statbar) ? zox_get_link(world, child, StatLink) : 0;
            if (zox_valid(stat) && zox_has(stat, StatState)) {
                const float level = zox_getv(stat, StatValue) / zox_getv(stat, StatValueMax);
                zox_tst_xr_wrist_bars++;
                zox_tst_xr_wrist_wrong += fabsf(zox_getv(child, BarLevel) - level) > 0.01f;
            }
            zox_tst_xr_wrist_levels(world, child);
        }
    }
}

byte zox_tst_xr_wrist_stats_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    const entity pane = zox_tst_xr_wrist_pane_get(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera) || !zox_valid(pane)) {
        zox_tst_waiting = "the xr camera on the character's head, the stat bars";
        return 0;
    }
    const int f = zox_tst_xr_wrist_frames;
    const int way = f / zox_tst_xr_wrist_hold;
    if (way == 2 && zox_getv(character, BodyDirty)) {
        zox_tst_waiting = "the body rebuilt without its right arm";
        return 0;
    }
    zox_tst_xr_wrist_frames++;
    zox_tst_progress(f);
    zox_tst_waiting = "the right hand held, moved, then armless";
    const float player = xr_player_height / 1.7f;
    xr_sim_script_hands_on = 1;
    xr_sim_script_hands[1] = float3_scale(way ? (float3) { 0.3f, -0.15f, -0.35f } : (float3) { 0.1f, -0.35f, -0.3f }, player);
    if (f % zox_tst_xr_wrist_hold != zox_tst_xr_wrist_hold - 1) {
        return 0;
    }
    if (way < 2) {
        zox_tst_xr_wrist_on[way] = zox_tst_xr_wrist_placed(world, pane);
        zox_tst_xr_wrist_pane[way] = zox_getv(pane, Position3D);
        if (way == 1) {
            zox_tst_xr_wrist_levels(world, pane);
            if (!zox_tst_xr_ghost_remove_arm(world, character)) {
                zox_tst_check(0, "the body has no right bicep to remove");
                return 1;
            }
        }
        return 0;
    }
    const float3 local = float4_rotate_float3(quaternion_inverse(zox_getv(xr_camera, Rotation3D)),
        float3_sub(zox_getv(pane, Position3D), zox_getv(xr_camera, Position3D)));
    zox_log("[tst] xr_wrist_stats: armless, the pane off the head [%.2f %.2f %.2f]", local.x, local.y, local.z);
    zox_tst_xr_wrist_top_left = zox_get_link(world, pane, FollowTargetLink) == xr_camera &&
        local.x < -0.05f && local.y > 0.05f && local.z < -0.2f;
    xr_sim_script_hands_on = 0;
    return 1;
}

void zox_tst_xr_wrist_stats_check(ecs* world) {
    (void) world;
    for (byte i = 0; i < 2; i++) {
        zox_tst_check(zox_tst_xr_wrist_on[i], "hold [%i]: the pane wasn't over the right wrist facing the view", i);
    }
    zox_tst_check(float3_distance(zox_tst_xr_wrist_pane[0], zox_tst_xr_wrist_pane[1]) > 0.1f,
        "the pane didn't move with the wrist");
    zox_tst_check(zox_tst_xr_wrist_bars >= 3, "only [%i] stat bars on the pane", zox_tst_xr_wrist_bars);
    zox_tst_check(!zox_tst_xr_wrist_wrong, "[%i] bars off their stats", zox_tst_xr_wrist_wrong);
    zox_tst_check(zox_tst_xr_wrist_top_left, "armless, the pane wasn't at the view's top left");
}

void zox_tsts_xr_wrist_stats(ecs* world) {
    zox_tst_add("xr_wrist_stats", zox_tst_xr_wrist_stats_ready, zox_tst_xr_wrist_stats_check, 120);
    zox_tst_set_setup("xr_wrist_stats", zox_tst_xr_sim_setup, 1);
}
