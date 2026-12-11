#include "timers.c"
#include "time_destroy.c"
#include "clock.c"

void zox_systems_timing(ecs* world) {
    // first in the frame's update, before what moves by them
    zox_system(
        clock_system,
        zoxp_update,
        [out] timing.ClockTime,
        [out] timing.ClockDelta,
    );
    zox_system(
        timer_system,
        zoxp_update,
        [in] TimerRate,
        [out] TimerState,
        [out] TimerTime
    );
    zox_system(
        destroy_in_time_system,
        zoxp_destroy,
        [out] timing.DestroyInTime
    );
}
