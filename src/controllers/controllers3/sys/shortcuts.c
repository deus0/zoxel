void qol_shortcuts_system(iter* it) {
    zox_sys_on_begin();
    byte toggle_fullscreen = 0;
    byte toggle_maximized = 0;
    zox_sys_world();
    // zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity devices[zox_children_capacity];
        if (player_terminal_open(world, e)) {
            continue;
        }
        uint length = zox_get_children_by_id(world, e, devices, zox_children_capacity, zox_id(Keyboard));
        for (uint j = 0; j < length; j++) {
            entity e2 = devices[j];
            if (keyboard_key_pressed(world, e2, zox_key_F11)) {
                toggle_fullscreen = 1;
            } else if (keyboard_key_pressed(world, e2, zox_key_F10)) {
                toggle_maximized = 1;
            }
#ifdef zox_debug
            else if (keyboard_key_pressed(world, e2, zox_key_F8)) {
                is_render_fog = !is_render_fog;     // fog off: debug builds only
            }
#endif
        }
    }
    if (toggle_fullscreen) {
        zox_toggle_fullscreen(world);
    }
    if (toggle_maximized) {
        zox_toggle_maximized(world);
    }
    zox_sys_on_end();
} zoxd_system(qol_shortcuts_system);
