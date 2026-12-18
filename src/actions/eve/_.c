#include "give.c"
#include "back.c"

void zox_events_actions(ecs* world) {
    zox_on_add(give_app_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(give_arg_event, [none] args.ArgInvoke);
    zox_on_add(actionbar_back_event, [none] slots.DataDirty, [none] slots.Slot);
}
