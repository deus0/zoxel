#include "halls.c"
#include "realm.c"
#include "faces.c"
#include "block_res.c"

// the test level (games/tst/level.c): no menu realm, tests that wait at the menu stay as short
void zox_tst_level_menu() {
    zoxel_menu_realm = 0;
}

void zox_tsts_zoxel_menu(ecs* world) {
    (void) world;
    zox_tst_add_level(zox_tst_level_menu);
    zox_tst_add("menu_halls", zox_tst_maths_ready, zox_tst_menu_halls_check, 10);
    zox_tst_add("menu_realm", zox_tst_menu_realm_ready, zox_tst_menu_realm_check, 120);
    zox_tst_set_setup("menu_realm", zox_tst_menu_realm_setup, 1);
    zox_tst_set_game("menu_realm");
    zox_tst_add("menu_faces", zox_tst_menu_faces_ready, zox_tst_menu_faces_check, 60);
    zox_tst_set_setup("menu_faces", zox_tst_menu_realm_setup, 1);
    zox_tst_set_game("menu_faces");
    zox_tst_set_manual("menu_faces");
    zox_tst_add("menu_block_res", zox_tst_menu_block_res_ready, zox_tst_menu_block_res_check, 30);
    zox_tst_set_setup("menu_block_res", zox_tst_menu_block_res_setup, 1);
    zox_tst_set_game("menu_block_res");
    zox_tst_add("xr_menu_realm", zox_tst_xr_menu_realm_ready, zox_tst_xr_menu_realm_check, 60);
    zox_tst_set_setup("xr_menu_realm", zox_tst_xr_menu_realm_setup, 1);
    zox_tst_set_game("xr_menu_realm");
}
