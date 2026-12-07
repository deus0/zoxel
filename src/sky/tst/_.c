#include "clouds.c"
#include "day_night.c"
#ifndef zox_module_universe
#include "sky_day.c"
#endif

void zox_tsts_sky(ecs* world) {
    zox_tsts_clouds(world);
    zox_tsts_day_night(world);
#ifndef zox_module_universe
    zox_tsts_sky_day(world);
#endif
}
