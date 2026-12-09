#include "settings.c"

static void zox_settings_bones_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_settings_bones(world, it->entities[i]);
    }
}

void zox_events_bones(ecs* world) {
    zox_on_add(zox_settings_bones_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        zox_settings_dirty_bones,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}