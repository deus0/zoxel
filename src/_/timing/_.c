double zox_delta_time_system = 0;
#include "set/_.c"
#include "com/_.c"
#include "mcr/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#include "timers/_.c"

void import_timing(ecs* world) {
    zox_module(timing);
    zox_components_timing(world);
    zox_systems_timing(world);
    initialize_time();
    zox_systems_timing_debug(world);
    zox_add_module(timers);
}
