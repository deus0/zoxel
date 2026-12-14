// Inputs: the touch screen's right joystick (a headset has no touch screen: its own, xr_settings)
void inputs_settings(ecs* world, entity app) {
#ifndef zox_xr
    setting_tags(world, spawn_setting_byte(world, app, "Right Touch Joystick", touch_look_joystick),
        zox_id(SettingTabInputs), zox_id(SettingTouchLookJoystick));
#else
    (void) world;
    (void) app;
#endif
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
