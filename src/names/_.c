
#include "com/_.c"
#include "sys/_.c"
#include "fun/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_names(ecs* world) {
    zox_module(names);
    zox_components_names(world);
    zox_systems_names(world);
#ifdef zox_tests
    zox_tsts_names();
#endif
}