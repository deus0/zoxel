// UI Scale setting: starts as the screen's auto scale (calculate_ui_scale), a saved one overrides it
//  - applies to uis spawned after it changes (respawning the options menu would end its slider drag)
// its settings, spawned on the app (App Initialize)
void ui_settings(ecs* world, entity e) {
    // the bounds calculate_ui_scale sets it in: a big screen's 4 was out of the slider's 3
    setting_tags(world, spawn_setting_float(world, e, "UI Scale", ui_scale, (float2) { 0.25f, 4 }), zox_id(SettingTabVideo), zox_id(SettingUIScale));
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void ui_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (!zox_has(e, SettingFloat) ||
            !zox_has(e, SettingUIScale))
        {
            continue;
        }
        const float value = zox_getv(e, SettingFloat);
        if (value > 0) {
            ui_scale = value;
        }
    }
}

static void ui_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        ui_settings(world, it->entities[i]);
    }
}

void ui_settings_events(ecs* world) {
    zox_on_add(ui_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        ui_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
