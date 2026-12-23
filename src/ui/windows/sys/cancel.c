// a selected element's window's close button, 0 if it has none
static entity menu_close_button(ecs* world, entity target) {
    const entity menu = zox_get_parent_by_id(world, target, zox_id(Window));
    return zox_valid(menu) ? zox_get_child_by_id_recursive(world, menu, zox_id(CloseButton)) : 0;
}

// closes a window as a click on its close button does
static void menu_close_click(ecs* world, entity player, entity close_button) {
    if (zox_valid(close_button)) {
        on_element_clicked(world, player, close_button);
        on_element_released(world, player, close_button);
    }
}

// the first Target of the player's devices, or of their zevices
static entity player_target(ecs* world, entity player) {
    if (!zox_valid(player)) {
        return 0;
    }
    iter it = zox_children(world, player);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            entity device = it.entities[j];
            if (!zox_has(device, Device) || zox_has(device, Disabled)) {
                continue;
            }
            if (zox_has(device, Target)) {
                entity target = zox_getv(device, Target);
                if (zox_valid(target)) {
                    zox_children_end(it);
                    return target;
                }
            }
            iter it2 = zox_children(world, device);
            while (zox_children_next(it2)) {
                for (int k = 0; k < it2.count; k++) {
                    entity zevice = it2.entities[k];
                    if (!zox_has(zevice, Zevice) || zox_has(zevice, Disabled)) {
                        continue;
                    }
                    if (zox_has(zevice, Target)) {
                        entity target = zox_getv(zevice, Target);
                        if (zox_valid(target)) {
                            zox_children_end(it2);
                            zox_children_end(it);
                            return target;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

// NOTE: Player cancel the menu!
void cancel_menu_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    byte cancel_type = zox_btn_b;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DeviceButtonType);
    zox_sys_in(ZeviceButton);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DeviceButtonType, type);
        zox_sys_i(ZeviceButton, clicked);
        if (dbg_log && devices_get_released_this_frame(clicked->value)) {
            zox_log("Button Released with type [%i]", type->value);
        }
        if (type->value != cancel_type || !devices_get_released_this_frame(clicked->value)) {
            continue;
        }
        entity device = zox_get_parent(world, e);
        if (!zox_valid(device) || zox_has(device, Keyboard)) {
            continue;
        }
        entity target = zox_has(device, Target) ? zox_getv(device, Target) : 0;
        if (!target) {
            target = zox_has(e, Target) ? zox_getv(e, Target) : 0;
        }
        if (!zox_valid(target)) {
            // zox_log("No Raycast Target");
            continue;
        }
        const entity close_button = menu_close_button(world, target);
        if (!zox_valid(close_button)) {
            continue;
        }
        // released
        // B ends a field's editing, as escape does (input_field_system), not its window
        if (zox_valid(input_field_focus)) {
            input_field_unfocus(world);
            continue;
        }
        entity player = zox_get_parent(world, device);
        menu_close_click(world, player, close_button);
    }
    zox_sys_on_end();
} zoxd_system(cancel_menu_system);

// NOTE: Player cancel the menu! (from keyboard)
void keyboard_cancel_menu_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!keyboard_key_pressed(world, e, zox_key_escape)) {
            continue;
        }
        entity player = zox_get_parent(world, e);
        entity target = 0;
        /*entity target = zox_has(player, Target) ? zox_getv(player, Target) : 0;
        if (!target) {
            target = zox_has(e, Target) ? zox_getv(e, Target) : 0;
        }*/
        // NOTE: Should be on the mouse pointer
        target = player_target(world, player);
        if (!zox_valid(target)) {
            if (dbg_log) {
                zox_log("Keyboard found no No Target");
            }
            continue;
        }
        menu_close_click(world, player, menu_close_button(world, target));
    }
    zox_sys_on_end();
} zoxd_system(keyboard_cancel_menu_system);

