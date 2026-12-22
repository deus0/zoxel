void keyboard_extract_system(iter* it) {
    zox_sys_on_begin();
    // a fake keyboard's keys are set by what fakes it (zox_keyboard_fake)
    const byte* state = zox_keyboard_fake ? NULL : sdl_get_keyboard_state();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(DeviceHasInput);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(DeviceHasInput, any_input);
        any_input->value = 0;
        iter keys = zox_children(world, e);
        while (zox_children_next(keys)) {
            for (int j = 0; j < keys.count; j++) {
                const entity key = keys.entities[j];
                if (!zox_has(key, ZeviceButton)) {
                    continue;
                }
                const byte keycode = zox_getv(key, DeviceButtonType);
                if (state && keycode > zox_key_none && keycode < zox_key_count) {
                    keyboard_set_key(world, key, state[keyboard_scancodes[keycode]]);
                }
                any_input->value |= devices_get_pressed(zox_getv(key, ZeviceButton));
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(keyboard_extract_system);
