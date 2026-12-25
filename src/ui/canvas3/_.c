
// #define zox_debug_billboard_system
float zox_ui_scale3 = 0.05f;
#include "com/_.c"
#include "set/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_canvas3(ecs* world) {
    zox_module(canvas3);
    zox_components_canvas3(world);
    zox_systems_canvas3(world);
    zox_on_add(on_ui_owner_died, [none] core.Dead);
    spawn_prefabs_canvas3(world);
#ifdef zox_tests
    zox_tsts_canvas3();
#endif
}
