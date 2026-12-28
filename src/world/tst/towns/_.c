// pictures of its towns
#include "aesthetic.c"
#include "view_home.c"

void zox_tsts_zoxel_towns(ecs* world) {
    (void) world;
    zox_tst_add("aesthetic_town", zox_tst_aesthetic_town_ready, zox_tst_aesthetic_town_check, 240);
    zox_tst_add("aesthetic_particles", zox_tst_aesthetic_particles_ready, zox_tst_aesthetic_particles_check, 240);
    zox_tst_set_app("aesthetic_town");
    zox_tst_set_app("aesthetic_particles");
    zox_tst_set_tool("aesthetic_town");        // the readme screenshots (bsh/tools/view_town.sh)
    zox_tst_set_tool("aesthetic_particles");   // bsh/tools/view_particles.sh
    zox_tst_add("view_home", zox_tst_view_home_ready, zox_tst_view_home_check, 360);
    zox_tst_set_app("view_home");
    zox_tst_set_tool("view_home");
}
