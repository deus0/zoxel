#include "blend.c"
#include "colors_lost.c"
#include "game_palette.c"
#include "clouds.c"
#include "day_night.c"
#include "sky_day.c"
#include "sky2.c"

void zox_tsts_sky(ecs* world) {
    zox_tsts_sky_blend();
    zox_tsts_sky_colors_lost();
    zox_tsts_sky_game_palette();
    zox_tsts_clouds(world);
    zox_tsts_day_night(world);
    zox_tsts_multiple_suns();
    zox_tsts_sky_day(world);
    zox_tsts_sky2();
}
