// Events: a call made later (delay_event): a function, its inputs and a time
#include "com/_.c"
#include "fun/delays.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_events(ecs* world) {
    zox_module(events);
    zox_components_events(world);
    zox_systems_events(world);
#ifdef zox_tests
    zox_tsts_events();
#endif
}
