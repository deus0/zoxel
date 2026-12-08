void inputs_settings(ecs* world, entity app) {
    setting_tags(world, spawn_setting_byte(world, app, "Right Touch Joystick", touch_look_joystick),
        zox_id(SettingTabInputs), zox_id(SettingTouchLookJoystick));
}

void inputs_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, SettingByte) && zox_has(e, SettingTouchLookJoystick)) {
            touch_look_joystick = zox_getv(e, SettingByte);
        }
    }
}

void inputs_settings_events(ecs* world) {
    zox_on_add(inputs_settings_on_dirty, [none] settings.Setting, [none] core.Dirty);
}
