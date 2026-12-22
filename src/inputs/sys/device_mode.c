// the mode a device is used in
static inline byte device_mode_of(ecs* world, entity device) {
    if (zox_has(device, Gamepad)) {
        return zox_device_mode_gamepad;
    }
    if (zox_has(device, Touchscreen)) {
        return zox_device_mode_touchscreen;
    }
    return zox_has(device, Keyboard) || zox_has(device, Mouse) ? zox_device_mode_keyboardmouse : zox_device_mode_none;
}

// NOTE: System responsible for device switching for a DeviceUser: to the mode of a device with input (DeviceHasInput,
//  set by every device's extract), once the devices of its mode have none
// TODO: Grab not used devices from DeviceManager instead of local ones
void device_switch_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    if (!auto_switch_device) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(DeviceModeDirty);
    zox_sys_out(DeviceMode);
    zox_sys_out(LastDeviceMode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(DeviceModeDirty, dirty);
        zox_sys_o(DeviceMode, mode);
        zox_sys_o(LastDeviceMode, last);
        if (dirty->value == zox_dirty_active) {
            dirty->value = 0;
            continue;
        }
        if (dirty->value != 0) { // zox_dirty_trigger) {
            continue;
        }
        if (device_switch_coop && !zox_has(e, DeviceLost)) {
            continue;
        }
        byte using_current = 0;
        entity used = 0;    // the first of another mode with input
        iter it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity e2 = it2.entities[j];
                if (!zox_has(e2, Device) || zox_has(e2, DeviceFeeder) || !zox_getv(e2, DeviceHasInput)) {
                    continue;
                }
                const byte device_mode = device_mode_of(world, e2);
                if (device_mode == mode->value) {
                    using_current = 1;
                } else if (!used && device_mode &&
                    // its A joins a player on the main menu (gamepad_a_joins), another button switches to it
                    !(device_mode == zox_device_mode_gamepad && gamepad_a_joins && device_button_down(world, e2, zox_btn_a)))
                {
                    used = e2;
                }
            }
        }
        if (using_current || !used) {
            continue;
        }
        const byte new_mode = device_mode_of(world, used);
        if (new_mode == zox_device_mode_gamepad) {
            // its gamepad: other gamepads can join as players (player_join_system)
            zox_link(world, e, GamepadLink, used);
        }
        // a device of its own again (the keyboard, the first player's): not lost any more
        if (zox_has(e, DeviceLost)) {
            zox_remove(e, DeviceLost);
        }
        it2 = zox_children(world, e);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                const entity e2 = it2.entities[j];
                if (zox_has(e2, Device) && !zox_has(e2, DeviceFeeder)) {
                    zox_set_tag(e2, Disabled, device_mode_of(world, e2) != new_mode);
                }
            }
        }
        last->value = mode->value;
        mode->value = new_mode;
        dirty->value = zox_dirty_active;
        disable_inputs_until_release(world, e);
        if (dbg_log) {
            zox_log("Device mode changed from [%i] to [%i]", last->value, new_mode);
        }
    }
    zox_sys_on_end();
} zoxd_system(device_switch_system);
