// this is used for visually representing data
#include "com/_.c"
#include "pre/_.c"
#include "sys/_.c"
#include "prof/_.c"
#include "fun/time.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

// TODO: Move into UIs
void import_plots(ecs* world) {
    zox_module(plots);
    zox_components_plots(world);
    zox_systems_plots(world);
    zox_systems_profiler(world);
    spawn_prefabs_plots(world);
#ifdef zox_tests
    zox_tsts_plots();
#endif
}
