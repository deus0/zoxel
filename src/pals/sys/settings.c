// its setting, how many pals can be out at once: spawned on the app, applied when it changes
static void pals_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        setting_tags(world, spawn_setting_byte_slider(world, it->entities[i], "Active Pals", pal_limit, pal_limit_bounds),
            zox_id(SettingTabWorld), zox_id(SettingPalLimit));
    }
}

static void pals_settings_changed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        pal_limit = zox_getv(it->entities[i], SettingByte);
    }
}

void pals_settings_events(ecs* world) {
    zox_on_add(pals_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(pals_settings_changed, [none] settings.Setting, [none] pals.SettingPalLimit, [none] core.Dirty);
}
