entity find_child_with_mtag_rec(ecs* world, entity e, entity tag, entity mtag, entity mtag2) {
    if (!zox_valid(e)) {
        return 0;
    }
    entity children[layouts2_children_capacity];
    uint count = zox_get_children(world, e, children, layouts2_children_capacity);
    for (uint i = 0; i < count; i++) {
        entity e2 = children[i];
        if (!zox_valid(e2)) {
            continue;
        }
        if (zox_has_id(e2, tag) && !zox_has_id(e2, mtag2) && !zox_has_id(e2, mtag2)) {
            return e2;
        }
        entity e3 = find_child_with_mtag_rec(world, e2, tag, mtag, mtag2);
        if (e3) {
            return e3;
        }
    }
    return 0;
}

void raycaster_select_first_button(ecs *world, entity e, entity window) {
    // entity button = find_child_with_mtag_rec(world, window, zox_id(NavigationElement), zox_id(Header), zox_id(CloseButton));
    entity button = zox_get_child_by_id_recursive(world, window, zox_id(NavigationStart));
    if (!button) {
        button = zox_get_child_by_id_recursive(world, window, zox_id(NavigationElement));
    }
    if (!button) {
        return;     // nothing in it to select (i.e. a stats window), or its elements not spawned yet
    }
    // zox_log("Navigation Beginning on Window [%s] element [%s]", zox_get_name(window), zox_get_name(button));
    raycaster_select_element(world, e, button);
    scroll_list_to_child(world, button);
}

static void navigation_device_mode_changed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_getv(e, DeviceModeDirty) == zox_dirty_active &&
            zox_getv(e, DeviceMode) != zox_device_mode_gamepad)
        {
            raycaster_select_element(world, e, 0);
        }
    }
}

void window_navigation_pending_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_is_prefab(e)) {
            zox_add(e, NavigationPending);
        }
    }
}

void navigation_pending_clear_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_get_child_by_id_recursive(world, e, zox_id(NavigationElement))) {
            zox_remove(e, NavigationPending);
        }
    }
    zox_sys_on_end();
} zoxd_system(navigation_pending_clear_system);

// NOTE: This is for gamepads to select ui in window
void element_navigation_begin_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Target, current);
        if (dbg_log >= 2) {
            zox_log("Navigator Seeking [%s]", zox_getn(e));
        }
        entity player = zox_get_parent(world, e);
        if (!zox_valid(player) ||
            !zox_has(player, DeviceMode)
        ) {
            zox_loge("Invalid Player on [Navigator]");
            continue;
        }
        byte device_mode = zox_getv(player, DeviceMode);
        if (keyboard_navigation_mode && device_mode == zox_device_mode_keyboardmouse) {
            device_mode = zox_device_mode_gamepad;
        }
        // not while playing (Navigator absent then): its menus, a dialogue or a bed's window are selected in
        if (device_mode != zox_device_mode_gamepad) {
            continue;
        }
        // its canvases (CanvasLink, many): one it shares with every player first (not its own: its PlayerLink isn't the
        //  player, the pause menu's), else the newest open one on its own; a closing one (UIClosing) skipped
        entity window = 0;
        for (byte pass = 0; pass < 2 && !window; pass++) {
            for (int k = 0; !window; k++) {
                const entity c = zox_get_link_index(world, player, CanvasLink, k);
                if (!c) {
                    break;
                }
                if ((zox_get_link(world, c, PlayerLink) != player) != !pass) {
                    continue;
                }
                iter it2 = zox_children(world, c);
                while (zox_children_next(it2)) {
                    for (int j = 0; j < it2.count; j++) {
                        const entity e2 = it2.entities[j];
                        if (zox_has(e2, Window) && !zox_has(e2, UIClosing) && !zox_has(e2, NavigationAside) &&
                            zox_get_child_by_id_recursive(world, e2, zox_id(NavigationElement))) {
                            window = e2;
                        }
                    }
                }
            }
        }
        if (!window || (zox_valid(current->value) && !zox_has(window, NavigationPending))) {
            continue;
        }
        raycaster_select_first_button(world, e, window);
    }
    zox_sys_on_end();
} zoxd_system(element_navigation_begin_system);
