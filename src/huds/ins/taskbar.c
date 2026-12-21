// The taskbar: a frame a ui (TaskbarData, taskbar_manager), its icon toggles it; a frame's ActiveState is its ui open
//  - 3D huds (zox_huds3D): spawn_window makes it a panel ahead of the player, raised above the menus
//  - LT and RT step through its uis, one open at a time (huds/sys/navigator.c)

entity taskbar_frame_toggle(ecs* world, entity frame, entity player);

// a taskbar ui's a hud (the action bar): it stays open beside the game windows
static byte taskbar_window_hud(ecs* world, entity window_id) {
    byte hud = 0;
    iter it = zox_children(world, taskbar_manager);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const TaskbarData* data = zox_has(it.entities[i], TaskbarData) ? zox_get(it.entities[i], TaskbarData) : NULL;
            hud |= data && data->component_id == window_id && data->hud;
        }
    }
    return hud;
}

// 3D huds: one game window open at a time (they can't be moved out of the way in VR yet): opening one closes the
//  others open by their frames, beside frame (its huds stay)
static void taskbar_close_others(ecs* world, entity frame, entity player) {
    if (!zox_huds3D || zox_getv(frame, ActiveState) || taskbar_window_hud(world, zox_getv(frame, TaskbarWindowID))) {
        return;
    }
    // collected first: toggling one changes its siblings
    entity_array_d* frames = zox_children_collect(world, zox_get_parent(world, frame), zox_id(TaskbarWindowID));
    for (size_t i = 0; i < frames->size; i++) {
        const entity other = frames->data[i];
        if (other != frame && zox_has(other, TaskbarWindowID) && zox_has(other, ActiveState) &&
            zox_getv(other, ActiveState) && !taskbar_window_hud(world, zox_getv(other, TaskbarWindowID))) {
            taskbar_frame_toggle(world, other, player);
        }
    }
    dispose_entity_array_d(frames);
}

// toggles a taskbar frame's ui for the player, returns it if opened
entity taskbar_frame_toggle(
    ecs* world,
    entity frame,
    entity player)
{
    if (!zox_valid(frame) ||
        !zox_has(frame, TaskbarWindowID) ||
        !zox_has(frame, SpawnWindowEvent) ||
        !zox_has(frame, ActiveState))
    {
        zox_loge("[taskbar_frame_toggle] Invalid [frame]");
        return 0;
    }
    taskbar_close_others(world, frame, player);
    entity window_id = zox_getv(frame, TaskbarWindowID);
    entity_fun window_fun = zox_getv(frame, SpawnWindowEvent);
    entity window = toggle_ui_with_id(
        world,
        window_fun,
        window_id,
        player);
    byte window_state = zox_valid(window);
    zox_setv(frame, ActiveState, window_state);
    zox_add(frame, ActiveStateDirty);
    if (window_state) {
        zox_link(world, window, ToggleLink, frame);
    }
    return window;
}

void taskbar_button_click_event(
    ecs *world,
    ClickEventData event)
{
    taskbar_frame_toggle(world, zox_get_parent(world, event.clicked), event.clicker);
}

// a ui with a frame in the taskbar: a hud (the actionbar) has none for a player navigating (player_navigates_uis), a
//  mouse or pointer opens it by its frame
static inline byte taskbar_shows(ecs* world, entity e, byte navigating) {
    return zox_has(e, TaskbarData) && !(navigating && zox_get(e, TaskbarData)->hud);
}

// its frames' count
static inline byte taskbar_shown_count(ecs* world, byte navigating) {
    byte count = 0;
    iter it = zox_children(world, taskbar_manager);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += taskbar_shows(world, it.entities[i], navigating);
        }
    }
    return count;
}

// the taskbar's frames on body, a ui each, in a row (2D or 3D: the prefabs)
static void taskbar_spawn_frames(
    ecs* world,
    entity canvas,
    entity body,
    entity prefab_frame,
    entity prefab_icon_,
    int frame_size,
    int icon_size,
    int padding,
    byte taskbar_count,
    byte navigating)
{
    byte dbg_log = 0;
    const int2 fsize = int2_single(frame_size);
    const int2 isize = int2_single(icon_size);
    int i = 0;
    iter it2 = zox_children(world, taskbar_manager);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e2 = it2.entities[j];
            if (!taskbar_shows(world, e2, navigating)) {
                continue;
            }
            const TaskbarData* data = zox_get(e2, TaskbarData);
            if (!zox_valid(data->component_id) ||
                !data->spawn
            ) {
                zox_loge("[%s]::[%s] TaskbarData Invalid [%i]:[%s]",
                    data->tooltip_text,
                    zox_getn(e2),
                    i,
                    zox_getn(data->component_id));
                i++;
                continue;
            }
            int2 position = (int2) {
                (int) ((i - (taskbar_count / 2.0f) + 0.5f) * (frame_size + padding)),
                0
            };
            entity frame = spawn_uic(
                world,
                prefab_frame,
                body,
                float2_half,
                position,
                fsize,
                fsize,
                default_fill_color_frame,
                default_outline_color_frame);
            zox_set_unique_name(frame, "taskbar_frame");
            zox_setv(frame, ChildIndex, i);     // its place in the row, LT and RT step by it
            // A link to the window ID
            zox_setv(frame, TaskbarWindowID, data->component_id);
            zox_setv(frame, SpawnWindowEvent, data->spawn);
            // Icon
            entity icon = spawn_ui(
                world,
                prefab_icon_,
                frame,
                float2_half,
                int2_zero,
                isize,
                isize);
            zox_set_unique_name(icon, "taskbar_icon");
            zox_setv(icon, ClickEvent, &taskbar_button_click_event);
            // its tooltip, 2D and 3D (added here: prefab_icon has none, a has check left every taskbar icon without one)
            zox_setv(icon, TooltipEvent, &tooltip_text_event);
            char tooltip_text[64];
            sprintf(tooltip_text, "%s", data->tooltip_text);
            set_TooltipText(world, icon, tooltip_text);
            clone_texture_file_to_entity(
                world,
                icon,
                data->texture_name);
            // Link to active window
            entity window = zox_get_child_by_id(
                world,
                canvas,
                data->component_id);
            if (zox_valid(window)) {
                zox_setv(frame, ActiveState, 1);
                zox_add(frame, ActiveStateDirty);
                zox_link(world, window, ToggleLink, frame);
            }
            i++;
            if (dbg_log) {
                zox_log("TaskbarData [%s]::[%s] - [%i]:[%i] - [%s]",
                    data->tooltip_text,
                    zox_getn(e2),
                    data->index,
                    i,
                    zox_getn(data->component_id));
            }
        }
    }
}


static int taskbar_width(int frame_count, int frame, byte hints) {
    const int gap = 4 * ui_scale;
    const int margin = (hints ? 28 : 8) * ui_scale;
    return frame_count * frame + int_max(0, frame_count - 1) * gap + 2 * margin;
}

static void taskbar_trigger_hints(ecs* world, entity body, byte show) {
    if (!zox_valid(body)) {
        return;
    }
    entity hints[2];
    const uint count = zox_get_children_by_id(world, body, hints, 2, zox_id(TaskbarTriggerHint));
    if (!show) {
        for (uint i = 0; i < count; i++) {
            zox_delete(hints[i]);
        }
        return;
    }
    if (count) {
        return;
    }
    const int font_size = int_max(1, 8 * ui_scale);
    const int2 size = { font_size * 2 + 4 * ui_scale, font_size + 4 * ui_scale };
    for (int i = 0; i < 2; i++) {
        const int inset = size.x / 2 + 4 * ui_scale;
        const entity hint = spawn_uic(world, prefab_element_frame, body, (float2) { i, 0.5f },
            (int2) { i ? -inset : inset, 0 }, size, size, style_fill(world, zox_id(Header)), style_outline(world, zox_id(Header)));
        link_element_style(world, hint, zox_id(Header));
        zox_add(hint, TaskbarTriggerHint);
        spawn_text(world, prefab_text, hint, int2_zero, float2_half, font_size,
            zox_alignment_centre, byte2_zero, i ? "RT" : "LT", color_white, color_black);
    }
}

entity spawn_taskbar(
    ecs* world,
    entity canvas)
{
    entity prefab_frame = prefab_frame_selectable;
    const entity player = zox_get_link(world, canvas, PlayerLink);
    const byte navigating = player_navigates_uis(world, player);
    // the bumpers' hints, a gamepad's: not XR's rays (its controllers a gamepad, the navigator off)
    const byte hints = zox_valid(player) && zox_getv(player, DeviceMode) == zox_device_mode_gamepad &&
        (!zox_xr_active || navigating);
    const byte taskbar_count = taskbar_shown_count(world, navigating);
    const int margin_y = 6 * ui_scale;
    byte2 padding = byte2_single(4 * ui_scale);
    int frame_size = (default_frame_size / 4) * ui_scale;
    int icon_size = (default_icon_size / 4) * ui_scale;
    if (!zox_huds3D && taskbar_count && zox_has(canvas, LayoutSize)) {
        // Size the buttons once so controller prompts can appear without overlapping them.
        const int room = zox_getv(canvas, LayoutSize).x - taskbar_width(taskbar_count, 0, 1);
        if (room > 0 && room / taskbar_count < frame_size) {
            frame_size = int_max(1, room / taskbar_count);
            icon_size = int_max(1, frame_size * default_icon_size / default_frame_size);
        }
    }
    int2 size = (int2) {
        taskbar_width(taskbar_count, frame_size, hints),
        frame_size + margin_y * 2
    };
    int2 position = (int2) {
        0,
        - size.y / 4
    };
    float2 anchor = (float2) {
        0.5f,
        1
    };
    byte header_font_size = 8 * ui_scale;
    byte2 header_padding = (byte2) {
        10 * ui_scale,
        4 * ui_scale
    };
    entity3 e2 = spawn_window(
        world,
        prefab_window,
        prefab_body,
        "",
        canvas,
        position,
        size,
        anchor,
        header_font_size,
        header_padding,
        NULL);
    entity e = e2.x;
    entity body = e2.z;
    zox_set_unique_name(e, "taskbar");
    zox_add(e, Taskbar);
    taskbar_spawn_frames(world, canvas, body, prefab_frame, prefab_icon, frame_size, icon_size, padding.x, taskbar_count, navigating);
    taskbar_trigger_hints(world, body, hints);
    // 3D huds: the window's a panel ahead of the player (spawn_window); raised above the menus
    if (zox_huds3D && ui_window3_pose) {
        float3 position;
        float4 rotation;
        float height = taskbar3_height;
        ui_window3_pose(world, e, canvas, float2_half, &height, &position, &rotation);
        zox_setv(e, Position3D, float3_add(position, float4_rotate_float3(rotation, (float3) { 0, taskbar3_above, 0 })));
        zox_setv(e, FollowOffset, ((float3) { 0, taskbar3_above, -huds3_distance }));
        zox_setv(e, Scale1, taskbar3_height);
    }
    return e;
}

// hook data
//int hook_index = -1;
/*for (int j = 0; j < taskbar_count; j++) {
 T askbarData new_hook = TaskbarDatas->data[j];   *
 if (new_hook.index == i) {
     hook_index = j;
     break;
     }
     }
     if (hook_index == -1) {
         zox_loge("hook_index [%i] not found.", i);
         continue;
         }
         TaskbarData hook = TaskbarDatas->data[hook_index];*/
