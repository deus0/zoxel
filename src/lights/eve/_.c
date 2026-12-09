// we should just add dirty hook to the settings entities
#include "settings.c"

static void app_initialize_lights_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        app_initialize_lights(world, it->entities[i]);
    }
}

void zox_events_lights(ecs* world) {
    zox_on_add(app_initialize_lights_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        lights_settings_observer_callback,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
