entity keyboard_get_key(ecs* world, entity keyboard, byte keycode) {
    iter it = zox_children(world, keyboard);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity key = it.entities[i];
            if (zox_has(key, ZeviceButton) && zox_getv(key, DeviceButtonType) == keycode) {
                zox_children_end(it);
                return key;
            }
        }
    }
    return 0;
}

byte keyboard_key_value(ecs* world, entity keyboard, byte keycode) {
    const entity key = keyboard_get_key(world, keyboard, keycode);
    return zox_valid(key) ? zox_getv(key, ZeviceButton) : 0;
}

byte keyboard_key_down(ecs* world, entity keyboard, byte keycode) {
    return devices_get_pressed(keyboard_key_value(world, keyboard, keycode));
}

byte keyboard_key_pressed(ecs* world, entity keyboard, byte keycode) {
    return devices_get_pressed_this_frame(keyboard_key_value(world, keyboard, keycode));
}

byte keyboard_key_released(ecs* world, entity keyboard, byte keycode) {
    return devices_get_released_this_frame(keyboard_key_value(world, keyboard, keycode));
}

void keyboard_set_key(ecs* world, entity key, byte pressed) {
    ZeviceButton* button = zox_getm(key, ZeviceButton);
    const byte old_value = button->value;
    const byte value = process_input_button(old_value, pressed);
    if (value == old_value) {
        return;
    }
    // Shortcuts read the sampled state in the same phase. Only the event tags need to wait for the merge.
    button->value = value;
    if (devices_get_pressed_this_frame(value)) {
        zox_add(key, KeyDown);
    } else if (devices_get_released_this_frame(value)) {
        zox_add(key, KeyUp);
    }
}

byte keyboard_is_any_input(ecs* world, entity keyboard) {
    iter it = zox_children(world, keyboard);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity key = it.entities[i];
            if (!zox_has(key, ZeviceButton) || !devices_get_pressed(zox_getv(key, ZeviceButton))) {
                continue;
            }
            switch (zox_getv(key, DeviceButtonType)) {
                case zox_key_enter:
                case zox_key_backspace:
                case zox_key_space:
                case zox_key_w:
                case zox_key_a:
                case zox_key_s:
                case zox_key_d:
                    zox_children_end(it);
                    return 1;
            }
        }
    }
    return 0;
}

// the keys pressed this frame taken (a focused text field's): systems after it see them held, not pressed
void keyboard_take_keys(ecs* world, entity keyboard) {
    iter it = zox_children(world, keyboard);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity key = it.entities[i];
            if (zox_has(key, ZeviceButton) && devices_get_pressed_this_frame(zox_getv(key, ZeviceButton))) {
                devices_set_pressed_this_frame(&zox_getm(key, ZeviceButton)->value, 0);
            }
        }
    }
}
