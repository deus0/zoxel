// Timing: clocks (a realm's, its terrain's, the things in it), timers, warmups and cooldowns, a life in seconds
//  - the frame's time (zox_current_time, zox_delta_time) is core's (src/_/time)
#include "com/_.c"
#include "sys/_.c"
#include "timers/_.c"

void import_timing(ecs* world) {
    zox_module(timing);
    zox_components_timing(world);
    zox_systems_timing(world);
    zox_add_module(timers);
}
