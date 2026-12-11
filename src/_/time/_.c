// The frame's time (zox_current_time, zox_delta_time), and each system's (the profiler): clocks and timers are timing's
double zox_delta_time_system = 0;
#include "set/_.c"
#include "com/_.c"
#include "mcr/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"

void initialize_time_core(ecs* world) {
    zox_components_time(world);
    zox_systems_time(world);
    initialize_time();
    zox_systems_timing_debug(world);
}
