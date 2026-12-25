#include "sea.c"
#include "sea_faces.c"
#include "town_maps.c"
#include "street_lights.c"
#include "town_build.c"
#include "home_ground.c"
#include "town_furniture.c"
#include "home_furniture.c"
#include "home_smash.c"
#include "home_sign.c"
#include "home_light.c"
#include "tunk_generate.c"
#include "highways_by_hand.c"
#include "tunk_refine.c"
#include "town_name.c"
#include "home_for_player.c"
#include "settled.c"
#include "map_markers.c"
#include "portals.c"
#include "portal_marker.c"
void zox_tsts_towns(ecs* world) {
    zox_tst_add("sea_level", zox_tst_sea_level_ready, zox_tst_sea_level_check, 120);
    zox_tst_set_args("sea_level", "--window 128x128");
    zox_tst_set_setup("sea_level", zox_tst_sea_level_setup, 1);
    zox_tst_set_app("sea_level");
    zox_tst_add("sea_faces", zox_tst_sea_faces_ready, zox_tst_sea_faces_check, 180);
    zox_tst_set_setup("sea_faces", NULL, 1);
    zox_tst_set_game("sea_faces");
    zox_tst_add("lakes", zox_tst_lakes_ready, zox_tst_lakes_check, 120);
    zox_tst_set_setup("lakes", NULL, 1);
    zox_tst_set_game("lakes");
    zox_tsts_town_maps(world);
    zox_tst_add("street_lights", zox_tst_street_lights_ready, zox_tst_street_lights_check, 60);
    zox_tst_set_setup("street_lights", NULL, 1);
    zox_tsts_map_town_markers(world);
    zox_tst_add("map_portal_marker", zox_tst_map_portal_marker_ready, zox_tst_map_portal_marker_check, 10);
    zox_tst_set_setup("map_portal_marker", NULL, 1);
    zox_tsts_town_build(world);
    zox_tsts_town_portals(world);
    zox_tsts_home_ground(world);
    zox_tsts_tunk_generate(world);
    zox_tsts_highways_by_hand(world);
    zox_tsts_tunk_refine(world);
    zox_tst_add("lamp_light", zox_tst_lamp_light_ready, zox_tst_lamp_light_check, 30);
    zox_tst_set_setup("lamp_light", NULL, 1);
    zox_tst_add("window_light", zox_tst_window_light_ready, zox_tst_window_light_check, 30);
    zox_tst_set_setup("window_light", NULL, 1);
    zox_tst_add("home_furniture", zox_tst_home_furniture_ready, zox_tst_home_furniture_check, 30);
    zox_tst_set_setup("home_furniture", NULL, 1);
    zox_tst_add("home_smash", zox_tst_home_furniture_ready, zox_tst_home_smash_check, 30);
    zox_tst_set_setup("home_smash", NULL, 1);
    zox_tst_add("home_signs", zox_tst_home_signs_ready, zox_tst_home_signs_check, 30);
    zox_tst_set_setup("home_signs", NULL, 1);
    zox_tst_add("home_light", zox_tst_home_light_ready, zox_tst_home_light_check, 120);
    zox_tst_set_setup("home_light", NULL, 1);
    zox_tst_add("home_light_border", zox_tst_home_light_border_ready, zox_tst_home_light_border_check, 120);
    zox_tst_set_setup("home_light_border", NULL, 1);
    zox_tst_add("region_settled", zox_tst_region_settled_ready, NULL, 30);
    zox_tst_set_setup("region_settled", NULL, 1);
    zox_tst_add("town_name", zox_tst_town_name_ready, zox_tst_town_name_check, 30);
    zox_tst_set_setup("town_name", NULL, 1);
    zox_tst_add("home_for_player", zox_tst_home_for_player_ready, zox_tst_home_for_player_check, 30);
    zox_tst_set_setup("home_for_player", NULL, 1);
}
