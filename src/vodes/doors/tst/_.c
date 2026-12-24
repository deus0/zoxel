#include "door_light.c"
#include "door_sky.c"
#include "door_save.c"
#include "door_glow.c"
#include "doors.c"
#include "doorway_open.c"
#include "door_in_cell.c"

void zox_tsts_doors(ecs* world) {
    zox_tst_add("door_in_cell", zox_tst_door_in_cell_ready, zox_tst_door_in_cell_check, 10);
#ifndef zox_module_universe
    zox_tst_add("door_light", zox_tst_door_light_ready, zox_tst_door_light_check, 30);
    zox_tst_set_args("door_light", "--window 128x128");
    zox_tst_set_setup("door_light", NULL, 1);
    zox_tst_add("door_save", zox_tst_door_save_ready, zox_tst_door_save_check, 120);
    zox_tst_set_args("door_save", "--window 128x128");
    zox_tst_set_setup("door_save", NULL, 1);
    zox_tst_add("door_glow", zox_tst_door_glow_ready, zox_tst_door_glow_check, 120);
    zox_tst_set_args("door_glow", "--window 128x128");
    zox_tst_set_setup("door_glow", NULL, 1);
    zox_tst_add("door_sky", zox_tst_door_sky_ready, zox_tst_door_sky_check, 30);
    zox_tst_set_args("door_sky", "--window 128x128");
    zox_tst_set_setup("door_sky", NULL, 1);
    zox_tst_add("doors", zox_tst_doors_ready, zox_tst_doors_check, 60);
    zox_tst_set_args("doors", "--window 128x128");
    zox_tst_set_setup("doors", NULL, 1);
    zox_tst_add("doorway_open", zox_tst_doorway_open_ready, zox_tst_doorway_open_check, 120);
    zox_tst_set_args("doorway_open", "--window 128x128");
    zox_tst_set_setup("doorway_open", NULL, 1);
    static const char* app_tests[] = { "door_glow", "door_light", "door_save", "door_sky", "doors", "doorway_open" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
#endif
}
