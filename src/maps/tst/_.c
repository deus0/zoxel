#include "map_pixel.c"
#include "markers.c"
#include "look.c"
#include "npc_markers.c"

void zox_tsts_maps(ecs* world) {
    zox_tsts_map_pixel(world);
    zox_tsts_map_markers(world);
    zox_tst_add("map_look", zox_tst_map_look_ready, zox_tst_map_look_check, 10);
    zox_tst_set_setup("map_look", NULL, 1);
    zox_tst_add("map_pan", zox_tst_map_pan_ready, zox_tst_map_pan_check, 20);
    zox_tst_set_setup("map_pan", NULL, 1);
    zox_tsts_map_npc_markers(world);
}
