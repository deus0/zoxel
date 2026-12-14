// tst: xr_actions, a headset's right trigger uses the selected action (controllers3/sys/trigger.c: RT is action A),
//  as a gamepad's and a mouse's do, with the 3D action bar up
//  - in a game on the simulator, the head pitched down at the ground ahead
//  - punch selected (an action bar slot without an item): RT, the action's used (its cooldown begun)
//  - a block selected (a block item, given to the action bar: the test level starts with none): RT, the cell before
//    the aimed one turns solid
//  - the trigger never jumps (it's not A)
//  - run: bash bsh/tst.sh xr_actions
int zox_tst_xr_act_stage = 0;
int zox_tst_xr_act_frames = 0;
byte zox_tst_xr_act_punch_slot = 255;
byte zox_tst_xr_act_block_slot = 255;
byte zox_tst_xr_act_punched = 0;
byte zox_tst_xr_act_triggered = 0;      // TriggerActionA seen
byte zox_tst_xr_act_jumped = 0;         // the character jumped while the trigger was used (it's not A)
byte zox_tst_xr_act_placed = 0;
int zox_tst_xr_act_before = -1;
int3 zox_tst_xr_act_cell;

// a realm's block item (an Item linked to a block)
static inline entity zox_tst_xr_act_block_item(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Item) && zox_valid(zox_get_link(world, it.entities[i], BlockLink))) {
                found = it.entities[i];
            }
        }
    }
    return found;
}

static inline byte zox_tst_xr_act_is_block(ecs* world, entity data) {
    const entity meta = zox_valid(data) ? zox_getp(world, data) : 0;
    return zox_valid(data) && (zox_valid(zox_get_link(world, data, BlockLink)) || (zox_valid(meta) && zox_valid(zox_get_link(world, meta, BlockLink))));
}

static inline void zox_tst_xr_act_next() {
    zox_tst_xr_act_stage++;
    zox_tst_xr_act_frames = 0;
}

// the action's been used: in its cooldown or warming up or active
static inline byte zox_tst_xr_act_used(ecs* world, entity action) {
    if (!zox_valid(action)) {
        return 0;
    }
    return (zox_has(action, CooldownAt) && zox_getv(action, CooldownAt) > 0) ||
        (zox_has(action, CooldownState) && zox_getv(action, CooldownState)) ||
        (zox_has(action, WarmupAt) && zox_getv(action, WarmupAt) > 0) ||
        (zox_has(action, Activate) && zox_getv(action, Activate));
}

byte zox_tst_xr_actions_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_act_frames;
    zox_tst_progress(zox_tst_xr_act_stage * 1000 + f);
    xr_script_head_euler = (float3) { -0.7f, 0, 0 };
    xr_script_buttons[zox_btn_rt] = 0;
    if (zox_has(character, TriggerActionA) && zox_getv(character, TriggerActionA)) {
        zox_tst_xr_act_triggered = 1;
    }
    zox_tst_xr_act_jumped |= zox_tst_xr_act_stage >= 1 && zox_getv(character, JumpState) != jump_state_none;
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    entity slots[zox_children_capacity];
    const uint count = zox_valid(actionbar) ? zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot)) : 0;
    switch (zox_tst_xr_act_stage) {
        case 0:
            zox_tst_waiting = "the action bar";
            if (f < 30 || !count) {
                return f > 600;
            }
            for (uint i = 0; i < count; i++) {
                const entity data = zox_get_link(world, slots[i], DataLink);
                if (!zox_valid(data)) {
                    continue;
                }
                const byte block = zox_tst_xr_act_is_block(world, data);
                if (block && zox_tst_xr_act_block_slot == 255) {
                    zox_tst_xr_act_block_slot = zox_getv(slots[i], ChildIndex);
                } else if (!block && !zox_has(data, Item) && zox_tst_xr_act_punch_slot == 255) {
                    zox_tst_xr_act_punch_slot = zox_getv(slots[i], ChildIndex);
                }
            }
            if (zox_tst_xr_act_block_slot == 255) {
                // none: one given, looked for again next frame
                static byte given = 0;
                if (!given) {
                    given = 1;
                    const entity item = zox_tst_xr_act_block_item(world, zox_get_link(world, character, RealmLink));
                    if (!zox_valid(item) || !add_item_to_slot_manager(world, actionbar, character, item, 4)) {
                        zox_tst_check(0, "no block item to give, or the action bar is full");
                        return 1;
                    }
                    zox_tst_xr_act_punch_slot = 255;
                    return 0;
                }
                if (f < 90) {
                    zox_tst_xr_act_punch_slot = 255;
                    return 0;
                }
            }
            zox_tst_xr_act_next();
            return 0;
        case 1:
            zox_tst_waiting = "punching";
            if (zox_tst_xr_act_punch_slot == 255) {
                zox_tst_xr_act_next();
                return 0;
            }
            zox_setv(character, ActionIndex, zox_tst_xr_act_punch_slot);
            xr_script_buttons[zox_btn_rt] = f >= 20 && f < 26;
            if (f > 20 && zox_tst_xr_act_used(world, zox_getv(character, ActiveAction))) {
                zox_tst_xr_act_punched = 1;
            }
            if (f > 90) {
                zox_tst_xr_act_next();
            }
            return 0;
        case 2:
            zox_tst_waiting = "placing";
            if (zox_tst_xr_act_block_slot == 255) {
                return 1;
            }
            zox_setv(character, ActionIndex, zox_tst_xr_act_block_slot);
            {
                const entity terrain = local_terrain;
                // the character's aim (its RaycastVoxelData, what placing reads: items/sys/activate.c)
                if (f == 20 && zox_has(character, RaycastVoxelData) && zox_valid(terrain)) {
                    const RaycastVoxelData* ray = zox_get(character, RaycastVoxelData);
                    // where placing puts it: the last cell's chunk and place in it (items/sys/activate.c)
                    zox_tst_xr_act_cell = zox_valid(ray->chunk_last) ? chunk_block_position(world, ray->chunk_last, ray->positionl_last) : ray->positionv_last;
                    zox_log("[tst] xr_actions: in range [%i] (distance [%.2f])", zox_has(character, RaycastRange) && ray->distance <= zox_getv(character, RaycastRange), ray->distance);
                    zox_tst_xr_act_before = ray->result ? terrain_voxel_at(world, terrain, zox_tst_xr_act_cell) : -1;
                    zox_log("[tst] xr_actions: aiming result [%i], the cell before [%i %i %i] voxel [%i]", ray->result,
                        zox_tst_xr_act_cell.x, zox_tst_xr_act_cell.y, zox_tst_xr_act_cell.z, zox_tst_xr_act_before);
                }
                xr_script_buttons[zox_btn_rt] = f >= 30 && f < 36;
                if (f == 120 && zox_valid(terrain) && zox_tst_xr_act_before == 0) {
                    zox_tst_xr_act_placed = terrain_voxel_at(world, terrain, zox_tst_xr_act_cell) > 0;
                }
            }
            if (f > 120) {
                xr_script_head_euler = float3_zero;
                return 1;
            }
            return 0;
    }
    return 0;
}

void zox_tst_xr_actions_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_actions: punch slot [%i] block slot [%i], RT triggered [%i], punched [%i], placed [%i] (the cell was [%i])",
        zox_tst_xr_act_punch_slot, zox_tst_xr_act_block_slot, zox_tst_xr_act_triggered, zox_tst_xr_act_punched,
        zox_tst_xr_act_placed, zox_tst_xr_act_before);
    zox_tst_check(zox_tst_xr_act_triggered, "the right trigger never triggered an action");
    zox_tst_check(!zox_tst_xr_act_jumped, "the right trigger jumped (pressed A)");
    zox_tst_check(zox_tst_xr_act_punch_slot != 255, "no punch on the action bar");
    zox_tst_check(zox_tst_xr_act_punched, "the right trigger didn't punch");
    zox_tst_check(zox_tst_xr_act_block_slot != 255, "no block on the action bar");
    zox_tst_check(zox_tst_xr_act_before == 0, "aiming at the ground, the cell before isn't air [%i]", zox_tst_xr_act_before);
    zox_tst_check(zox_tst_xr_act_placed, "the right trigger didn't place the block");
}

void zox_tsts_xr_actions(ecs* world) {
    zox_tst_add("xr_actions", zox_tst_xr_actions_ready, zox_tst_xr_actions_check, 120);
    zox_tst_set_setup("xr_actions", zox_tst_xr_sim_setup, 1);
}

// tst: xr_huds, the game huds on the simulator don't share one spawn pose
entity zox_tst_xr_hud_stats = 0;
entity zox_tst_xr_hud_actions = 0;
entity zox_tst_xr_hud_map = 0;

byte zox_tst_xr_huds_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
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
    zox_tst_add("xr_huds", zox_tst_xr_huds_ready, zox_tst_xr_huds_check, 120);
    zox_tst_set_setup("xr_huds", zox_tst_xr_sim_setup, 1);
}

// tst: xr_stats, looking at the right hand reveals its stats over it, then they fade while still looking
byte zox_tst_xr_stats_stage = 0;
byte zox_tst_xr_stats_initial = 0;
byte zox_tst_xr_stats_shown = 0;
byte zox_tst_xr_stats_above = 0;
byte zox_tst_xr_stats_faded = 0;

byte zox_tst_xr_stats_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity panel = zox_get_child_by_id(world, canvas, zox_id(StatBars));
    const entity hand = xr_controllers[xr_hand_right];
    if (!zox_valid(panel) || !zox_valid(hand) || !zox_has(hand, Position3D)) {
        return 0;
    }
    const float3 hand_at = zox_getv(hand, Position3D);
    if (!zox_tst_xr_stats_stage) {
        zox_tst_xr_stats_initial = zox_has(panel, AutoHidden) && zox_getv(panel, LocalScale1) == 0;
        zox_tst_xr_stats_stage = 1;
        xr_script_head_euler = float3_zero;
        xr_sim_script_hands_on = 1;
        xr_sim_script_hands[1] = (float3) { 0, 0, -0.4f };
    }
    const byte shown = !zox_has(panel, AutoHidden) && zox_getv(panel, LocalScale1) > 0.99f;
    if (shown && zox_tst_xr_stats_stage == 1) {
        const float3 at = zox_getv(panel, Position3D);
        zox_tst_xr_stats_above = at.y > hand_at.y && fabsf(at.x - hand_at.x) < 0.01f && fabsf(at.z - hand_at.z) < 0.01f;
        zox_tst_xr_stats_shown = 1;
        zox_tst_xr_stats_stage = 2;
    }
    zox_tst_progress(zox_tst_xr_stats_stage * 1000 + zox_getv(panel, LocalScale1));
    if (zox_tst_xr_stats_stage == 2 && zox_has(panel, AutoHidden) && zox_getv(panel, LocalScale1) < 0.01f) {
        zox_tst_xr_stats_faded = 1;
        xr_sim_script_hands_on = 0;
        xr_script_head_euler = float3_zero;
        return 1;
    }
    return 0;
}

void zox_tst_xr_stats_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_stats_initial, "the XR stats weren't hidden before the right-hand look");
    zox_tst_check(zox_tst_xr_stats_shown, "looking at the right hand didn't show the stats");
    zox_tst_check(zox_tst_xr_stats_above, "the stats didn't appear above the right hand");
    zox_tst_check(zox_tst_xr_stats_faded, "the stats didn't fade after their hold");
}

void zox_tsts_xr_stats(ecs* world) {
    zox_tst_add("xr_stats", zox_tst_xr_stats_ready, zox_tst_xr_stats_check, 120);
    zox_tst_set_setup("xr_stats", zox_tst_xr_sim_setup, 1);
}

// tst: xr_actionbar, the 3D actionbar stays close below the head and follows the player moving in the room
byte zox_tst_xr_actionbar_started = 0;
byte zox_tst_xr_actionbar_below = 0;
float3 zox_tst_xr_actionbar_before;
float3 zox_tst_xr_actionbar_camera_before;
byte zox_tst_xr_actionbar_moved = 0;
byte zox_tst_xr_actionbar_close = 0;

byte zox_tst_xr_actionbar_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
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
    zox_tst_xr_actionbar_close |= float3_distance(at, head) < actionbar3_distance * 1.2f;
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
    zox_tst_set_setup("xr_actionbar", zox_tst_xr_sim_setup, 1);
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
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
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
    zox_tst_set_setup("xr_window_follow", zox_tst_xr_sim_setup, 1);
}

// tst: xr_billboards, a 3D panel follows the simulated camera's facing without inheriting head roll
entity zox_tst_xr_billboard = 0;
byte zox_tst_xr_billboard_turned = 0;

byte zox_tst_xr_billboards_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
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
    zox_tst_set_setup("xr_billboards", zox_tst_xr_sim_setup, 1);
}

// tst: xr_pointing, the right hand's ray selects a 3D button, then clears it when turned away
entity zox_tst_xr_point_button = 0;
byte zox_tst_xr_point_hit = 0;
byte zox_tst_xr_point_cleared = 0;
byte zox_tst_xr_point_stage = 0;

byte zox_tst_xr_pointing_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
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
    zox_tst_set_setup("xr_pointing", zox_tst_xr_sim_setup, 1);
}
