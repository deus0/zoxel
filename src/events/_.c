// Events: a call made later (delay_event): a function, its inputs and a time
#include "com/_.c"
#include "fun/delays.c"
#include "sys/_.c"

void import_events(ecs* world) {
    zox_module(events);
    zox_components_events(world);
    zox_systems_events(world);
}
