void keyboard_extract_system(iter* it) {
    zox_sys_on_begin();
    if (zox_keyboard_fake) {
        zox_sys_on_end();
        return;
    }
    const byte* state = sdl_get_keyboard_state();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        iter keys = zox_children(world, e);
        while (zox_children_next(keys)) {
            for (int j = 0; j < keys.count; j++) {
                const entity key = keys.entities[j];
                if (!zox_has(key, ZeviceButton)) {
                    continue;
                }
                const byte keycode = zox_getv(key, DeviceButtonType);
                if (keycode > zox_key_none && keycode < zox_key_count) {
                    keyboard_set_key(world, key, state[keyboard_scancodes[keycode]]);
                }
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(keyboard_extract_system);
