// a player navigating its uis by stick or dpad: gamepad mode and a navigator on (an XR hand's DeviceNavigator is off in
//  its pointer mode); a mouse or a pointer clicks instead. Its actionbar's hidden in its menus, shown with its inventory,
//  no taskbar frame (doc/design/ui.md), LT and RT step its menus
byte player_navigates_uis(ecs* world, entity player) {
    entity navigators[1];
    return zox_valid(player) && zox_has(player, DeviceMode) && zox_getv(player, DeviceMode) == zox_device_mode_gamepad &&
        zox_get_children_by_id(world, player, navigators, 1, zox_id(DeviceNavigator));
}

// clears the taskbar frame linked to a window: left with ActiveState 1 it would reopen through
//  taskbar_close_others when the next window's frame is toggled, leaving two game windows open
static void clear_taskbar_frame(ecs* world, entity window) {
    entity toggle = zox_get_link(world, window, ToggleLink);
    if (zox_valid(toggle)) {
        zox_setv(toggle, ActiveState, 0);
        zox_add(toggle, ActiveStateDirty);
    }
}

// nested function (GCC extension)
void on_closed_taskbar_window(
    ecs *world,
    ClickEventData data)
{
    entity window = zox_get_parent_by_id(
        world,
        data.clicked,
        zox_id(Window));
    if (!zox_valid(window)) {
        zox_loge("Close button couldn't find window [%s]",
            zox_getn(data.clicked));
        return;
    }
    entity toggle = zox_get_link(world, window, ToggleLink);
    if (zox_valid(toggle)) {
        /*zox_log("[on_closed_taskbar_window] Window [%s] has [Toggle] %s", zox_getn(window), zox_getn(toggle));*/
        zox_setv(toggle, ActiveState, 0);
        zox_add(toggle, ActiveStateDirty);
    } else {
        zox_loge("Window [%s] Invalid [ToggleLink]",
            zox_getn(window));
    }
    ui_pop_out(world, window);
}

// NOTE: window has just spawned, we can only use set with it
// TODO: Move to a system for TaskbarWindow or regular window..!
void link_window_to_taskbar(
    ecs* world,
    entity window,
    entity canvas,
    entity window_id)
{
    byte dbg_log = 0;
    if (!zox_valid(window)) {
        zox_loge("[on_spawned_taskbar_window] Invalid Window");
        return;
    }
    if (!zox_valid(canvas)) {
        zox_loge("[on_spawned_taskbar_window] Invalid Canvas");
        return;
    }
    entity taskbar = zox_get_child_by_id(
        world,
        canvas,
        zox_id(Taskbar));
    if (!zox_valid(taskbar)) {
        zox_loge("[on_spawned_taskbar_window] Invalid Taskbar");
        return;
    }
    entity taskbar_body = zox_get_child_by_id(
        world,
        taskbar,
        zox_id(WindowBody));
    if (!zox_valid(taskbar_body)) {
        zox_loge("[on_spawned_taskbar_window] Invalid taskbar_body");
        return;
    }
    // get children taskbar icons and see if window has any of them
    entity toggle = 0;
    iter it = zox_children(world, taskbar_body);
    while (!toggle && zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity e2 = it.entities[j];
            if (!zox_has(e2, TaskbarWindowID)) {
                continue;
            }
            entity id = zox_getv(e2, TaskbarWindowID);
            if (dbg_log) {
                zox_log("Frame [%s] had ID [%s] =? [%s]",
                    zox_get_name(e2),
                    zox_get_name(id),
                    zox_get_name(window_id));
            }
            if (window_id == id) { // zox_has_id(window, id)) {
                toggle = e2;
                zox_children_end(it);
                break;
            }
        }
    }
    if (zox_valid(toggle)) { //  && zox_has(toggle, Toggle)) {
        zox_link(world, window, ToggleLink, toggle);
        zox_setv(toggle, ActiveState, 1);
        zox_add(toggle, ActiveStateDirty);
    } else {
        zox_loge("Window could not find Toggle [%s]",
            zox_getn(toggle));
    }
}

// closes a canvas's game uis, the taskbar's (items, stats, the map..), but its huds (TaskbarData hud: the action bar)
//  - on death, and on resume for a navigator (a gamepad can't move them out of the way as a mouse can)
void close_game_uis(ecs* world, entity canvas) {
    if (!zox_valid(canvas) || !zox_valid(taskbar_manager)) {
        return;
    }
    iter it2 = zox_children(world, taskbar_manager);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity e2 = it2.entities[j];
            if (!zox_has(e2, TaskbarData)) {
                continue;
            }
            const TaskbarData* data = zox_get(e2, TaskbarData);
            if (data->hud || !zox_valid(data->component_id)) {
                continue;
            }
            const entity window = zox_get_child_by_id(world, canvas, data->component_id);
            if (zox_valid(window)) {
                clear_taskbar_frame(world, window);
                zox_delete(window);
            }
        }
    }
}
