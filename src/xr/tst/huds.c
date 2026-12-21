// tst: xr_huds, the game huds in play on the huds fixture don't share one spawn pose
entity zox_tst_xr_hud_stats = 0;
entity zox_tst_xr_hud_actions = 0;
entity zox_tst_xr_hud_map = 0;

byte zox_tst_xr_huds_test_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    zox_tst_xr_hud_stats = zox_get_child_by_id(world, canvas, zox_id(StatBars));
    zox_tst_xr_hud_actions = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
    zox_tst_xr_hud_map = zox_get_child_by_id(world, canvas, zox_id(Minimap));
    return zox_valid(zox_tst_xr_hud_stats) && zox_valid(zox_tst_xr_hud_actions) &&
        zox_has(zox_tst_xr_hud_stats, Position3D) && zox_has(zox_tst_xr_hud_actions, Position3D);
}

void zox_tst_xr_huds_check(ecs* world) {
    const float3 stats = zox_getv(zox_tst_xr_hud_stats, Position3D);
    const float3 actions = zox_getv(zox_tst_xr_hud_actions, Position3D);
    zox_tst_check(float3_distance(stats, actions) > 0.05f, "the stats and actionbar share a 3D spawn pose");
    zox_tst_check(!zox_valid(zox_tst_xr_hud_map), "3D UI mode spawned a minimap instead of using the full map");
    (void) world;
}

void zox_tsts_xr_huds(ecs* world) {
    zox_tst_add("xr_huds", zox_tst_xr_huds_test_ready, zox_tst_xr_huds_check, 120);
    zox_tst_set_setup("xr_huds", zox_tst_xr_stick_setup, 1);
}

// tst: xr_actionbar, the 3D actionbar stays close below the head and follows the player moving in the room
byte zox_tst_xr_actionbar_started = 0;
byte zox_tst_xr_actionbar_below = 0;
float3 zox_tst_xr_actionbar_before;
float3 zox_tst_xr_actionbar_camera_before;
byte zox_tst_xr_actionbar_moved = 0;
byte zox_tst_xr_actionbar_close = 0;

byte zox_tst_xr_actionbar_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity actionbar = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
    if (!zox_valid(actionbar) || !zox_is_linked_any(world, actionbar, FollowTargetLink)) {
        return 0;
    }
    const float3 at = zox_getv(actionbar, Position3D);
    const float3 head = zox_getv(xr_camera, Position3D);
    const float3 up = float4_rotate_float3(zox_getv(xr_camera, Rotation3D), float3_up);
    // under the view by its drop, and close once it's eased there (doc/design/vr.md)
    const byte below = float3_dot(float3_sub(at, head), up) < -actionbar3_drop * 0.9f;
    // its offset ahead and below: 0.44m at 0.35 ahead, 0.27 down (it was ahead alone, nearly level)
    const float offset = sqrtf(actionbar3_distance * actionbar3_distance + actionbar3_drop * actionbar3_drop);
    zox_tst_xr_actionbar_close |= float3_distance(at, head) < offset * 1.2f;
    if (!zox_tst_xr_actionbar_started) {
        zox_tst_xr_actionbar_below = below;
        zox_tst_xr_actionbar_before = at;
        zox_tst_xr_actionbar_camera_before = head;
        zox_tst_xr_actionbar_started = 1;
        xr_sim_script_head_position.x += 0.5f;
        return 0;
    }
    zox_tst_progress(float3_distance(head, zox_tst_xr_actionbar_camera_before) + float3_distance(at, zox_tst_xr_actionbar_before));
    zox_tst_xr_actionbar_moved = below && float3_distance(head, zox_tst_xr_actionbar_camera_before) > 0.2f &&
        float3_distance(at, zox_tst_xr_actionbar_before) > 0.2f;
    return zox_tst_xr_actionbar_moved && zox_tst_xr_actionbar_close;
}

void zox_tst_xr_actionbar_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_actionbar_below, "the actionbar wasn't below the head");
    zox_tst_check(zox_tst_xr_actionbar_close, "the actionbar wasn't close to the head");
    zox_tst_check(zox_tst_xr_actionbar_moved, "the actionbar didn't follow the head moving in the room");
}

void zox_tsts_xr_actionbar(ecs* world) {
    zox_tst_add("xr_actionbar", zox_tst_xr_actionbar_ready, zox_tst_xr_actionbar_check, 120);
    zox_tst_set_setup("xr_actionbar", zox_tst_xr_stick_setup, 1);
}

// tst: xr_window_follow, a game window opened from the taskbar's spawn path follows and stays ahead of the head
byte zox_tst_xr_window_started = 0;
byte zox_tst_xr_window_apart = 0;
byte zox_tst_xr_window_invalid = 0;
byte zox_tst_xr_window_ahead = 0;
byte zox_tst_xr_window_moved = 0;
float3 zox_tst_xr_window_before;
float3 zox_tst_xr_window_head_before;

byte zox_tst_xr_window_follow_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const entity player = zox_players[0];
    const entity canvas = zox_get_link(world, player, CanvasLink);
    entity window = zox_get_child_by_id(world, canvas, zox_id(MenuBody));
    if (!zox_valid(window)) {
        window = spawn_player_menu_body(world, player);
        return 0;
    }
    if (!zox_is_linked_any(world, window, FollowTargetLink) || zox_get_link(world, window, FollowTargetLink) != xr_camera) {
        zox_tst_xr_window_invalid = 1;
        return 1;
    }
    const float3 at = zox_getv(window, Position3D);
    const float3 head = zox_getv(xr_camera, Position3D);
    if (!zox_tst_xr_window_started) {
        zox_tst_xr_window_started = 1;
        zox_tst_xr_window_before = at;
        zox_tst_xr_window_head_before = head;
        xr_sim_script_head_position.x += 0.5f;
        return 0;
    }
    const float3 forward = float4_rotate_float3(zox_getv(xr_camera, Rotation3D), (float3) { 0, 0, -1 });
    const byte ahead = float3_dot(float3_sub(at, head), forward) > 0.2f;
    zox_tst_xr_window_ahead |= ahead;
    entity taskbar = zox_get_child_by_id(world, canvas, zox_id(Taskbar));
    if (!zox_valid(taskbar)) {
        taskbar = spawn_taskbar(world, canvas);
    }
    if (zox_valid(taskbar)) {
        zox_tst_xr_window_apart = float3_distance(at, zox_getv(taskbar, Position3D)) > 0.1f;
    }
    zox_tst_progress(float3_distance(head, zox_tst_xr_window_head_before) + float3_distance(at, zox_tst_xr_window_before));
    zox_tst_xr_window_moved = float3_distance(head, zox_tst_xr_window_head_before) > 0.2f &&
        float3_distance(at, zox_tst_xr_window_before) > 0.2f;
    return zox_tst_xr_window_moved;
}

void zox_tst_xr_window_follow_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_tst_xr_window_invalid, "the game window lacks its follow target or is not following the camera");
    zox_tst_check(zox_tst_xr_window_ahead, "the game window wasn't in front of the camera");
    zox_tst_check(zox_tst_xr_window_apart, "the game window overlapped the taskbar");
    zox_tst_check(zox_tst_xr_window_moved, "the game window didn't follow the camera moving");
}

void zox_tsts_xr_window_follow(ecs* world) {
    zox_tst_add("xr_window_follow", zox_tst_xr_window_follow_ready, zox_tst_xr_window_follow_check, 120);
    zox_tst_set_setup("xr_window_follow", zox_tst_xr_stick_setup, 1);
}

// tst: xr_billboards, a 3D panel follows the simulated camera's facing without inheriting head roll
entity zox_tst_xr_billboard = 0;
byte zox_tst_xr_billboard_turned = 0;

byte zox_tst_xr_billboards_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    if (!zox_valid(zox_tst_xr_billboard)) {
        float3 at;
        float4 rotation;
        huds3_pose(world, zox_players[0], 1, &at, &rotation);
        zox_tst_xr_billboard = spawn_canvas3(world, prefab_canvas3, at, 0.2f, int2_single(32));
        xr_script_head_euler = (float3) { -0.2f, 0.4f, 0 };
        return 0;
    }
    const float4 actual = zox_getv(zox_tst_xr_billboard, Rotation3D);
    const float4 expected = quaternion_without_roll(zox_getv(xr_camera, Rotation3D));
    const float dot = float4_dot(actual, expected);
    zox_tst_xr_billboard_turned |= fabsf(actual.y) > 0.01f;
    return fabsf(dot) > 0.9999f;
}

void zox_tst_xr_billboards_check(ecs* world) {
    (void) world;
    const float4 actual = zox_getv(zox_tst_xr_billboard, Rotation3D);
    zox_tst_check(zox_tst_xr_billboard_turned, "the billboard never turned towards the camera");
    const float3 right = float4_rotate_float3(actual, float3_right);
    zox_tst_check(fabsf(right.y) < 0.001f, "the billboard inherited the head's roll");
}

void zox_tsts_xr_billboards(ecs* world) {
    zox_tst_add("xr_billboards", zox_tst_xr_billboards_ready, zox_tst_xr_billboards_check, 120);
    zox_tst_set_setup("xr_billboards", zox_tst_xr_stick_setup, 1);
}

// tst: xr_pointing, the right hand's ray selects a 3D button, then clears it when turned away
entity zox_tst_xr_point_button = 0;
byte zox_tst_xr_point_hit = 0;
byte zox_tst_xr_point_cleared = 0;
byte zox_tst_xr_point_stage = 0;

byte zox_tst_xr_pointing_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    if (!zox_valid(zox_tst_xr_point_button)) {
        float3 at;
        float4 rotation;
        huds3_pose(world, zox_players[0], 1, &at, &rotation);
        const entity canvas = spawn_canvas3(world, prefab_canvas3, at, 0.4f, int2_single(32));
        zox_tst_xr_point_button = spawn_element3(world, prefab_button3, canvas, float2_centre, int2_zero, int2_single(32));
        xr_sim_script_aims_on = 1;
        xr_sim_script_aims[1] = (float3) { 0, 0, -0.4f };
        xr_sim_script_aim_rotations[1] = quaternion_identity;
        return 0;
    }
    const entity hand = xr_controllers[xr_hand_right];
    const entity pointer = zox_get_child_by_id(world, hand, zox_id(ZevicePointer));
    const entity target = zox_valid(pointer) ? zox_getv(pointer, Target) : 0;
    if (!zox_tst_xr_point_stage && target == zox_tst_xr_point_button) {
        zox_tst_xr_point_hit = 1;
        zox_tst_xr_point_stage = 1;
        xr_sim_script_aim_rotations[1] = quaternion_from_axis_angle(float3_up, M_PI);
        return 0;
    }
    if (zox_tst_xr_point_stage && !target) {
        zox_tst_xr_point_cleared = 1;
        xr_sim_script_aims_on = 0;
        return 1;
    }
    zox_tst_progress(zox_tst_xr_point_stage + (target == zox_tst_xr_point_button));
    return 0;
}

void zox_tst_xr_pointing_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_point_hit, "the hand ray didn't select the 3D button");
    zox_tst_check(zox_tst_xr_point_cleared, "turning away didn't clear the 3D selection");
}

void zox_tsts_xr_pointing(ecs* world) {
    zox_tst_add("xr_pointing", zox_tst_xr_pointing_ready, zox_tst_xr_pointing_check, 120);
    zox_tst_set_setup("xr_pointing", zox_tst_xr_stick_setup, 1);
}
