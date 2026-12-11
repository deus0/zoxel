#include "destroy_in_frame.c"

void zox_systems_time(ecs* world) {
    zox_system(
        destroy_in_frame_system,
        zoxp_destroy,
        [none] core.DestroyInFrame
    );
    zox_system_1(
        iterate_time_system,
        zoxp_time,
        0
    );
}
