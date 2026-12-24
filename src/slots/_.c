#include "com/_.c"
#include "sta/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#ifdef zox_tests
#include "tst/types.c"
#endif

void import_slots(ecs* world) {
    zox_module(slots);
    zox_components_slots(world);
    zox_spawn_prefabs_slots(world);
#ifdef zox_tests
    zox_tsts_slots(world);
#endif
}
