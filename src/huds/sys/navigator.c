// The navigator: LT and RT step through the taskbar's uis while paused, one open at a time
//  - the one the navigator's in (the one it last opened, else its selection's window, else the first open in the
//      row's order: ChildIndex) closes,
//      the one beside it opens, wrapping round; none open, RT opens the first, LT the last
//  - others stay open (a hud, i.e. the action bar, is a taskbar ui too); one beside it already open is moved into
//  - each through the taskbar's own toggle (taskbar_frame_toggle), so its frames light as a click lights them
//  - the navigators' selections are cleared: they select the new ui's first element (the top window, ui/navigation)
//      (element_navigation_begin_system), so a gamepad reaches every ui, not only the one it began in
//  - 2D and 3D taskbars alike (spawn_taskbar: spawn_window, 3D on 3D huds)
#define navigator_frames_max 32

// the taskbar's frames in the row's order
int navigator_frames(ecs* world, entity canvas, entity* frames) {
    const entity taskbar = zox_get_child_by_id(world, canvas, zox_id(Taskbar));
    const entity body = zox_valid(taskbar) ? zox_get_child_by_id(world, taskbar, zox_id(WindowBody)) : 0;
    if (!zox_valid(body)) {
        return 0;
    }
    int count = 0;
    iter it = zox_children(world, body);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity e2 = it.entities[j];
            if (count < navigator_frames_max && zox_has(e2, TaskbarWindowID) && zox_has(e2, ChildIndex)) {
                frames[count++] = e2;
            }
        }
    }
    for (int a = 1; a < count; a++) {
        const entity e2 = frames[a];
        const uint index = zox_getv(e2, ChildIndex);
        int b = a;
        while (b > 0 && zox_getv(frames[b - 1], ChildIndex) > index) {
            frames[b] = frames[b - 1];
            b--;
        }
        frames[b] = e2;
    }
    return count;
}

entity navigator_opened = 0;     // the ui it last opened or moved into (the local player's)
static byte navigator_opened_kept = 0;  // it was open already (a hud: the action bar): left open when moved off

// the ui of frame index moved into (open already, a hud: left open after) or opened; one that doesn't open (the mirror
//  before its character's mesh is made) is passed for the next in direction
static entity navigator_enter(ecs* world, entity player, entity canvas, entity* frames, int count, int index, int direction) {
    entity window = 0;
    for (int tries = 0; tries < count && !zox_valid(window); tries++, index = (index + direction + count) % count) {
        navigator_opened_kept = zox_getv(frames[index], ActiveState);
        window = navigator_opened_kept ? zox_get_child_by_id(world, canvas, zox_getv(frames[index], TaskbarWindowID)) :
            taskbar_frame_toggle(world, frames[index], player);
    }
    navigator_opened = window;
    return window;
}

// steps the player's taskbar uis by direction (1 RT, -1 LT), returns the ui opened
entity navigator_shift(ecs* world, entity player, int direction) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return 0;
    }
    entity frames[navigator_frames_max];
    const int count = navigator_frames(world, canvas, frames);
    if (!count) {
        return 0;
    }
    entity devices[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, player, devices, zox_children_capacity, zox_id(DeviceNavigator));
    // the window the selection's in
    entity selected_window = 0;
    for (uint i = 0; i < length && !selected_window; i++) {
        const entity target = zox_getv(devices[i], Target);
        selected_window = zox_valid(target) ? zox_get_parent_by_id(world, target, zox_id(Window)) : 0;
    }
    int current = -1;
    if (zox_valid(navigator_opened) && !zox_has(navigator_opened, UIClosing)) {
        for (int i = 0; i < count && current < 0; i++) {
            if (zox_getv(frames[i], ActiveState) && zox_has_id(navigator_opened, zox_getv(frames[i], TaskbarWindowID))) {
                current = i;
            }
        }
    }
    for (int i = 0; i < count && current < 0; i++) {
        if (zox_getv(frames[i], ActiveState) && zox_valid(selected_window) &&
            zox_has_id(selected_window, zox_getv(frames[i], TaskbarWindowID))) {
            current = i;
        }
    }
    for (int i = 0; i < count && current < 0; i++) {
        if (zox_getv(frames[i], ActiveState)) {
            current = i;
        }
    }
    const int next = current < 0 ? (direction > 0 ? 0 : count - 1) : (current + direction + count) % count;
    const byte current_kept = navigator_opened_kept && zox_valid(navigator_opened) && current >= 0 &&
        zox_has_id(navigator_opened, zox_getv(frames[current], TaskbarWindowID));
    if (current >= 0 && current != next && !current_kept) {
        taskbar_frame_toggle(world, frames[current], player);  // closed
    }
    const entity window = navigator_enter(world, player, canvas, frames, count, next, direction);
    // the navigators select within the new ui
    for (uint i = 0; i < length; i++) {
        raycaster_select_element(world, devices[i], 0);
    }
    return window;
}

// the player's game menus opened (Y, R): the row's first ui opens, the navigators' selections in it (a hud open
//  already, the action bar, isn't where it starts: stepping from it opened the one after it)
entity navigator_open_first(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    entity frames[navigator_frames_max];
    const int count = zox_valid(canvas) ? navigator_frames(world, canvas, frames) : 0;
    if (!count) {
        return 0;
    }
    const entity window = navigator_enter(world, player, canvas, frames, count, 0, 1);
    entity devices[zox_children_capacity];
    const uint length = zox_get_children_by_id(world, player, devices, zox_children_capacity, zox_id(DeviceNavigator));
    for (uint i = 0; i < length; i++) {
        raycaster_select_element(world, devices[i], 0);
    }
    return window;
}

// the first game menu opened, once the taskbar's frames are there and in order (spawned after it, ChildIndex), while
//  still in the menus
void delayed_open_game_menu(ecs* world, entity e) {
    if (!zox_valid(e) || zox_getv(e, PlayerState) != zox_player_state_paused) {
        return;
    }
    const entity canvas = zox_get_link(world, e, CanvasLink);
    entity frames[navigator_frames_max];
    if (!zox_valid(canvas) || !navigator_frames(world, canvas, frames)) {
        delay_event(world, &delayed_open_game_menu, e, 0.05f);
        return;
    }
    navigator_open_first(world, e);
}

// B's selection (its device's, else its own, as cancel_menu_system finds it) in a window with a close button: B closes
//  that (cancel_menu_system)
static byte navigator_selection_closes(ecs* world, entity button) {
    const entity device = zox_get_parent(world, button);
    entity target = zox_has(device, Target) ? zox_getv(device, Target) : 0;
    if (!target && zox_has(button, Target)) {
        target = zox_getv(button, Target);
    }
    const entity window = zox_valid(target) ? zox_get_parent_by_id(world, target, zox_id(Window)) : 0;
    return zox_valid(window) && zox_valid(zox_get_child_by_id_recursive(world, window, zox_id(CloseButton)));
}

// B in the game menus with nothing to close by a close button (none selected: a window just opened or closed, the
//  map's pan view, the taskbar): the ui the navigator opened closes, else the game menus (a gamepad's and XR's way out)
static void navigator_back(ecs* world, entity player, entity button) {
    if (navigator_selection_closes(world, button)) {
        return;
    }
    const entity frame = zox_valid(navigator_opened) ? zox_get_link(world, navigator_opened, ToggleLink) : 0;
    if (zox_valid(frame) && !zox_has(navigator_opened, UIClosing) && !navigator_opened_kept) {
        taskbar_frame_toggle(world, frame, player);
        navigator_opened = 0;
        return;
    }
    toggle_game_menus(world, player);
}

// a device's ray (an XR hand's) on a ui element: its trigger clicks that, it doesn't step; a navigating device's ray is
//  off (ui3_raycast_system), its selection the stick's
static byte navigator_ray_on_ui(ecs* world, entity device) {
    const entity pointer = zox_has(device, ElementRaycaster) && !zox_has(device, Navigator) ?
        zox_get_child_by_id(world, device, zox_id(ZevicePointer)) : 0;
    return zox_valid(pointer) && zox_valid(zox_getv(pointer, Target));
}

// a pointer (a device with a ray: an XR hand) of the player's navigates (its navigator on: L3 R3); off, the pointers'
//  triggers only click with their rays (doc/design/vr.md Inputs)
static byte navigator_pointer_on(ecs* world, const entity* devices, uint length) {
    for (uint i = 0; i < length; i++) {
        if (zox_has(devices[i], ElementRaycaster) && zox_has(devices[i], DeviceNavigator)) {
            return 1;
        }
    }
    return 0;
}

// LT or RT pressed this frame on any of the player's devices, while it navigates (player_navigates_uis); B on a
//  gamepad (XR's controllers too) with nothing to close: navigator_back
void navigator_shift_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value != zox_player_state_paused || zox_getv(e, DeviceMode) != zox_device_mode_gamepad) {
            continue;
        }
        // a pointer's triggers (an XR hand's ray, its navigator off, or on a ui) click, they don't step
        const byte navigating = player_navigates_uis(world, e);
        entity back = 0;    // B pressed
        int direction = 0;
        entity devices[zox_children_capacity];
        const uint length = zox_get_children_by_id(world, e, devices, zox_children_capacity, zox_id(Device));
        const byte pointer_on = navigator_pointer_on(world, devices, length);
        for (uint j = 0; j < length; j++) {
            if (!zox_valid(devices[j]) || zox_has(devices[j], Disabled)) {
                continue;
            }
            const byte clicks_only = navigator_ray_on_ui(world, devices[j]) ||
                (zox_has(devices[j], ElementRaycaster) && !pointer_on);
            entity zevices[zox_children_capacity];
            const uint zevices_length = zox_get_children(world, devices[j], zevices, zox_children_capacity);
            for (uint k = 0; k < zevices_length; k++) {
                const entity e3 = zevices[k];
                if (zox_has(e3, Disabled) || !zox_has(e3, ZeviceButton) || !devices_get_pressed_this_frame(zox_getv(e3, ZeviceButton))) {
                    continue;
                }
                const byte type = zox_getv(e3, DeviceButtonType);
                if (type == zox_btn_b && !zox_has(devices[j], Keyboard)) {
                    back = e3;
                } else if (clicks_only) {
                    continue;
                } else if (type == zox_btn_lt) {
                    direction--;
                } else if (type == zox_btn_rt) {
                    direction++;
                }
            }
        }
        if (back) {
            navigator_back(world, e, back);
        } else if (direction && navigating) {
            navigator_shift(world, e, direction > 0 ? 1 : -1);
        }
    }
    zox_sys_on_end();
} zoxd_system(navigator_shift_system);
