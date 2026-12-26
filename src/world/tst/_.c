// what its worlds are, in game: terrain, towns, dungeons, the sky and its music
#include "sky/_.c"
#include "maps/_.c"
#include "terrains/_.c"
#include "towns/_.c"
#include "dungeons/_.c"
#include "caves/_.c"
#include "town_guards.c"
#include "realm_biomes.c"
#include "solar.c"
#include "menu_music.c"
#include "forest.c"

void zox_tsts_zoxel_world(ecs* world) {
    zox_tsts_town_guards(world);
    zox_tsts_zoxel_sky(world);
    zox_tsts_zoxel_maps(world);
    zox_tsts_zoxel_dungeons(world);
    zox_tsts_zoxel_caves(world);
    zox_tsts_zoxel_terrains(world);
    zox_tsts_zoxel_towns(world);
    zox_tsts_zoxel_forest(world);
    zox_tst_add("realm_biomes", zox_tst_realm_biomes_ready, zox_tst_realm_biomes_check, 60);
    zox_tst_set_app("realm_biomes");
    zox_tst_add("zoxel_solar", zox_tst_zoxel_solar_ready, zox_tst_zoxel_solar_check, 60);
    zox_tst_set_app("zoxel_solar");
    zox_tst_add("menu_music", zox_tst_menu_music_ready, zox_tst_menu_music_check, 60);
    zox_tst_set_setup("menu_music", NULL, 1);
    zox_tst_set_app("menu_music");
}
