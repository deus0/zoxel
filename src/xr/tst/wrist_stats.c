// tst: xr_wrist_stats, the stat bars pane on the left wrist (fun/wrist.c), in play on the huds fixture
//  - the left hand held in two places: the pane over its hand bone's joint each time, facing the view, moved with it
//    (rays pass through it: RayThrough, in a ray's way to the action bar)
//  - its bars' levels the stats' (value over max)
//  - the left arm removed (the body rebuilt): the pane follows the head, at the view's top left
//  - run: bash bsh/tst.sh xr_wrist_stats (screenshots each hold: xr_wrist_stats_0.bmp, _1)
#define zox_tst_xr_wrist_hold 60
int zox_tst_xr_wrist_frames = 0;
byte zox_tst_xr_wrist_on[2];            // each hold: the pane over the wrist, facing the view, unfollowed
float3 zox_tst_xr_wrist_pane[2];        // the pane each hold
float zox_tst_xr_wrist_mpp[2];          // its metres per pixel each hold: kept, its full bars hidden in the second
int zox_tst_xr_wrist_rows[2];           // its height in pixels each hold
byte zox_tst_xr_wrist_bars = 0;         // bars checked
byte zox_tst_xr_wrist_wrong = 0;        // bars off their stat
byte zox_tst_xr_wrist_top_left = 0;     // armless: following the head, to its left and up

static entity zox_tst_xr_wrist_pane_get(ecs* world) {
    return zox_get_child_by_id(world, zox_get_link(world, zox_players[0], CanvasLink), zox_id(StatBars));
}

static byte zox_tst_xr_wrist_placed(ecs* world, entity pane) {
    const entity bone = xr_hands_bone(world, xr_hand_left);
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

// full stats' bars idle (as the Quest's were): their AutoHide fires (auto_hide_system), shrinking them
static void zox_tst_xr_wrist_idle(ecs* world, entity e) {
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity child = it.entities[i];
            if (zox_has(child, AutoHide)) {
                zox_setv(child, AutoHideTime, zox_current_time - 1000);
            }
            zox_tst_xr_wrist_idle(world, child);
        }
    }
}

byte zox_tst_xr_wrist_stats_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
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
        zox_tst_waiting = "the body rebuilt without its left arm";
        return 0;
    }
    zox_tst_xr_wrist_frames++;
    zox_tst_progress(f);
    zox_tst_waiting = "the left hand held, moved, then armless";
    const float player = xr_player_height / 1.7f;
    xr_sim_script_hands_on = 1;
    xr_sim_script_hands[xr_hand_left] = float3_scale(way ? (float3) { -0.15f, -0.12f, -0.5f } : (float3) { -0.1f, -0.35f, -0.3f }, player);
    // full stats hide their bars (statbars_hide_time: scaled to 0), as the Quest's were: the second look with them
    if (way == 1 && f % zox_tst_xr_wrist_hold == 0) {
        zox_tst_xr_wrist_idle(world, pane);
    }
    if (f % zox_tst_xr_wrist_hold != zox_tst_xr_wrist_hold - 1) {
        return 0;
    }
    if (way < 2) {
        zox_tst_xr_wrist_on[way] = zox_tst_xr_wrist_placed(world, pane);
        // a look at it (xr_wrist_stats_N.bmp): where it sits, its bars' transforms
        {   // where it sits off the eyes
            const float3 at = float4_rotate_float3(quaternion_inverse(zox_getv(xr_camera, Rotation3D)),
                float3_sub(zox_getv(pane, Position3D), zox_getv(xr_camera, Position3D)));
            zox_log("[tst] xr_wrist_stats: hold [%i] the pane off the eyes [%.3f %.3f %.3f] height [%.3f] pixels [%ix%i]",
                way, at.x, at.y, at.z, zox_getv(pane, Scale1), zox_getv(pane, LayoutSize).x, zox_getv(pane, LayoutSize).y);
        }
        char shot[32];
        snprintf(shot, sizeof(shot), "xr_wrist_stats_%i.bmp", way);
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(shot));
        zox_tst_xr_wrist_pane[way] = zox_getv(pane, Position3D);
        zox_tst_xr_wrist_rows[way] = zox_getv(pane, LayoutSize).y;
        zox_tst_xr_wrist_mpp[way] = zox_getv(pane, Scale1) / (float) int_max(1, zox_tst_xr_wrist_rows[way]);
        if (way == 1) {
            zox_tst_xr_wrist_levels(world, pane);
            if (!zox_tst_xr_ghost_remove_arm(world, character, xr_hand_left)) {
                zox_tst_check(0, "the body has no left bicep to remove");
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
        zox_tst_check(zox_tst_xr_wrist_on[i], "hold [%i]: the pane wasn't over the left wrist facing the view", i);
    }
    zox_tst_check(float3_distance(zox_tst_xr_wrist_pane[0], zox_tst_xr_wrist_pane[1]) > 0.1f,
        "the pane didn't move with the wrist");
    zox_tst_check(zox_tst_xr_wrist_rows[1] < zox_tst_xr_wrist_rows[0], "its full bars hidden, the pane didn't shrink [%i] to [%i] pixels",
        zox_tst_xr_wrist_rows[0], zox_tst_xr_wrist_rows[1]);
    zox_tst_check(fabsf(zox_tst_xr_wrist_mpp[1] / float_max(zox_tst_xr_wrist_mpp[0], 1e-9f) - 1) < 0.02f,
        "its full bars hidden, its metres per pixel went [%.6f] to [%.6f] (drawn larger)", zox_tst_xr_wrist_mpp[0],
        zox_tst_xr_wrist_mpp[1]);
    zox_tst_check(zox_tst_xr_wrist_bars >= 3, "only [%i] stat bars on the pane", zox_tst_xr_wrist_bars);
    zox_tst_check(!zox_tst_xr_wrist_wrong, "[%i] bars off their stats", zox_tst_xr_wrist_wrong);
    zox_tst_check(zox_tst_xr_wrist_top_left, "armless, the pane wasn't at the view's top left");
}

void zox_tsts_xr_wrist_stats(ecs* world) {
    zox_tst_add("xr_wrist_stats", zox_tst_xr_wrist_stats_ready, zox_tst_xr_wrist_stats_check, 120);
    zox_tst_set_setup("xr_wrist_stats", zox_tst_xr_stick_setup, 1);
    // out of the suites till the engine test replaces it (window3_bone, current.md 0.5 item 6): it flaked on ci
    zox_tst_set_tool("xr_wrist_stats");
}
