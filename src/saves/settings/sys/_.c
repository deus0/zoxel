#include "save.c"
#include "load.c"

void saves_settings(ecs* world, entity app) {
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, app, "No Saves", zox_no_saves),
        zox_id(SettingTabDebug), zox_id(SettingNoSaves));
#else
    (void) world;
    (void) app;
#endif
}

static void saves_settings_on_dirty(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity setting = it->entities[i];
        if (zox_has(setting, SettingNoSaves)) {
            set_no_saves(zox_getv(setting, SettingByte));
        }
    }
}

void zox_systems_settings(ecs* world) {
    zox_on_add(saves_settings_on_dirty, [none] settings.Setting, [none] core.Dirty);
    zox_system(
        setting_save_system,
        zoxp_update,
        [none] core.Update,
        [none] settings.Setting
    );
    // Can we take in game name from App??
    zox_system(
        settings_load_system,
        zoxp_update,
        [in] core.ZoxName,
        [out] settings.LoadSettings,
        [none] !core.PreInitialize,
        [none] !core.Initialize,
    );
}
