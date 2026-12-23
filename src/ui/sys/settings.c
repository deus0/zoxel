// UI Scale setting: starts as the biggest its window fits (calculate_ui_scale) and follows it, a saved or slid one stays
//  as long as it fits
//  - applies to uis spawned after it changes; the options menu opens again as its slider is let go (huds)
static inline float2 ui_scale_bounds(float fits) {
    return (float2) { fits / 2, fits };
}

// its settings, spawned on the app (App Initialize)
void ui_settings(ecs* world, entity app) {
    const float fits = calculate_ui_scale(zox_getv(app, WindowSize));
    if (!zox_settings_is_from_args("UI Scale")) {
        ui_scale = fits;
    }
    const entity e = spawn_setting_float(world, app, "UI Scale", ui_scale, ui_scale_bounds(fits));
    zox_setv(e, SettingDefault, fits);
    setting_tags(world, e, zox_id(SettingTabVideo), zox_id(SettingUIScale));
}

// an app's window changed: what fits it now
void ui_scale_window_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(WindowSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(WindowSize, window);
        const entity setting = zox_get_child_by_id(world, e, zox_id(SettingUIScale));
        if (!zox_valid(setting) || !window->value.x || !window->value.y) {
            continue;
        }
        const float fits = calculate_ui_scale(window->value);
        const float value = zox_getv(setting, SettingFloat);
        const byte follows = value == zox_getv(setting, SettingDefault);
        zox_setv(setting, SettingDefault, fits);
        zox_setv(setting, SettingFloatBounds, ui_scale_bounds(fits));
        if (follows || value > fits) {
            zox_setv(setting, SettingFloat, fits);
            zox_add(setting, Dirty);
        }
    }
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
    zox_on_add(ui_scale_window_event, [in] apps.WindowSize, [none] apps.App, [none] apps.WindowSizeDirty);
    zox_on_add(
        ui_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
