#include "settings.c"
#include "summon.c"

static void ai_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        ai_settings(world, it->entities[i]);
    }
}

void zox_events_ai(ecs* world) {
    zox_on_add(ai_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(summon_app_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(summon_arg_event, [none] args.ArgInvoke);
    zox_on_add(
        ai_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}