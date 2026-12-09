// its settings, spawned on the app (App Initialize)
void npcs_settings(ecs* world, entity e) {
    setting_tags(world, spawn_setting_byte_slider(world, e, "Npc Spawn", character_spawn_rate_max ? character_spawn_rate_max - 1 : 0, character_spawn_rate_limits), zox_id(SettingTabWorld), zox_id(SettingNpcSpawn));
    setting_tags(world, spawn_setting_byte_slider(world, e, "Npc Range", character_spawn_distance, character_spawn_distance_limits), zox_id(SettingTabWorld), zox_id(SettingNpcRange));
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, e, "No Npcs", disable_npcs), zox_id(SettingTabDebug), zox_id(SettingNoNpcs));
    // spawn_setting_byte(world, e, "Smooth Lighting", zox_smooth_lighting);
#endif
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void npcs_settings_on_dirty(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingByte)) {
            byte value = zox_getv(e, SettingByte);
            if (zox_has(e, SettingNpcSpawn)) {
                character_spawn_rate_max = value + 1;
            } else if (zox_has(e, SettingNpcRange)) {
                character_spawn_distance = value;
            } else if (zox_has(e, SettingNoNpcs)) {
                disable_npcs = value;
            }
            if (dbg_log) {
                zox_log("Byte Setting [%s] Set [%i]", name->value, value);
            }
        }
    }
}

static void npcs_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        npcs_settings(world, it->entities[i]);
    }
}

void npcs_settings_events(ecs* world) {
    zox_on_add(npcs_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        npcs_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
