// its settings, spawned on the app (App Initialize)
void rendering_settings(ecs* world, entity e) {
    setting_tags(world, spawn_setting_float(world, e, "Fog", fog_density / fog_settings_mul,
        fog_setting_bounds), zox_id(SettingTabVideo), zox_id(SettingFog));
    setting_tags(world, spawn_setting_byte_slider(world, e, "Downscale", viewport_downscale, (byte2) { 1, 8 }), zox_id(SettingTabVideo), zox_id(SettingDownscale));
    // a chunk's lods and a streamed in mesh dithered from one to the next (sys/mesh_fade.c), else swapped at once
    setting_tags(world, spawn_setting_byte(world, e, "Fades", mesh_fades), zox_id(SettingTabVideo), zox_id(SettingFades));
    setting_tags(world, spawn_setting_byte(world, e, "Face View", render_face_view), zox_id(SettingTabDebug), zox_id(SettingFaceView));
    setting_tags(world, spawn_setting_float(world, e, "Face Grid", render_face_grid, (float2) { 0.001f, 8 }),
        zox_id(SettingTabDebug), zox_id(SettingFaceGrid));
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void rendering_settings_on_dirty(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingFloat)) {
            float value = zox_getv(e, SettingFloat);
            if (dbg_log) {
                zox_log("Float Setting [%s] Set [%f]", name->value, value);
            }
            if (zox_has(e, SettingFog)) {
                fog_density = value * fog_settings_mul;
            } else if (zox_has(e, SettingFaceGrid)) {
                render_face_grid = value;
            }
        } else if (zox_has(e, SettingByte)) {
            byte value = zox_getv(e, SettingByte);
            if (dbg_log) {
                zox_log("Byte Setting [%s] Set [%i]", name->value, value);
            }
            if (zox_has(e, SettingDownscale)) {
                viewport_downscale = value;
                entity app = zox_get_parent(world, e);
                zox_add(app, WindowSizeDirty);
            } else if (zox_has(e, SettingFaceView)) {
                render_face_view = value;
            } else if (zox_has(e, SettingFades)) {
                mesh_fades = value;
            }
        }
    }
}

static void rendering_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        rendering_settings(world, it->entities[i]);
    }
}

void rendering_settings_events(ecs* world) {
    zox_on_add(rendering_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        rendering_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
