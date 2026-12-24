// the game's tests: what plays the game, the player (controllers/tst) or the whole of it, by the module it tests
#include "sky/_.c"
#include "maps/_.c"
#include "actions/_.c"
#include "characters/_.c"
#include "parts/_.c"
#include "huds/_.c"
#include "vodes/_.c"
#include "stats/_.c"
#include "terrains/_.c"
#include "towns/_.c"
#include "dungeons/_.c"
#include "caves/_.c"
#include "models/_.c"
#include "xr/_.c"
#include "npc_clothes.c"
#include "town_guards.c"
#include "camera_mode_presses.c"
#include "build_views.c"
#include "realm_generate.c"
#include "realm_biomes.c"

// tst: boot_menu, zoxel boots into its start menu (eve/, on zox_game_boot), once, and no other menu
//  - the game went boot, then none (the menu)
//  - run: bash bsh/tst.sh boot_menu
double zox_tst_bm_time = 0;

byte zox_tst_boot_menu_ready(ecs* world) {
    zox_tst_waiting = "the start menu";
    const entity player = zox_players[0];
    if (!zox_valid(player) || !zox_valid(zox_get_link(world, player, MenuStart))) {
        return 0;
    }
    if (!zox_tst_bm_time) {
        zox_tst_bm_time = zox_current_time;
    }
    return zox_current_time - zox_tst_bm_time > 1;     // a second on: no second menu came
}

void zox_tst_boot_menu_check(ecs* world) {
    zox_tst_check(files_are_ready(world, main_app), "Booted arrived before the file manager was ready");
    const entity player = zox_players[0];
    const entity canvas = zox_get_link(world, player, CanvasLink);
    int starts = 0;
    iter it2 = zox_children(world, canvas);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            starts += zox_has(it2.entities[j], MenuStart);
        }
    }
    zox_tst_check(starts == 1, "[%i] start menus, expected 1", starts);
    zox_tst_check(zox_tst_menus_open(world, canvas) == 0, "[%i] other menus open", zox_tst_menus_open(world, canvas));
    zox_tst_check(zox_getv(local_game, GameState) == zox_game_none, "game state [%i], not none",
        zox_getv(local_game, GameState));
    zox_tst_check(zox_getv(local_game, LastGameState) == zox_game_boot, "the last game state [%i], not boot",
        zox_getv(local_game, LastGameState));
    entity models[4];
    const int scene_models = zox_get_children_by_id(world, main_app, models, 4, zox_id(VoxMesh));
    zox_tst_check(!scene_models, "a non-gameplay test kept [%i] start scene vox models", scene_models);
}

void zox_tst_start_scene_check(ecs* world) {
    entity models[4];
    const int scene_models = zox_get_children_by_id(world, main_app, models, 4, zox_id(VoxMesh));
    zox_tst_check(scene_models == 1, "the game booted with [%i] start scene vox models, expected one", scene_models);
}

// tst: zoxel_solar, a realm generating gets its sun in its solar step (sys/solar.c), its sunset from its seed;
//  generated again it has its one sun, not two
//  - run: bash bsh/tst.sh zoxel_solar
entity zox_tst_solar_realm = 0;
byte zox_tst_solar_generated = 0;
uint zox_tst_solar_suns = 0;
color_rgb zox_tst_solar_sunset;

byte zox_tst_zoxel_solar_ready(ecs* world) {
    zox_tst_waiting = "the realm generated twice";
    if (!zox_tst_solar_realm) {
        zox_tst_solar_realm = zox_ins(world, prefab_realm);
        zox_setv(zox_tst_solar_realm, Seed, 1234);
        realm_generate_start(world, zox_tst_solar_realm);
        return 0;
    }
    zox_tst_progress(zox_tst_solar_generated * 100 + zox_getv(zox_tst_solar_realm, GenerateCounter));
    if (realm_generating(world, zox_tst_solar_realm)) {
        return 0;
    }
    if (++zox_tst_solar_generated == 1) {
        realm_generate_start(world, zox_tst_solar_realm);
        return 0;
    }
    entity suns[4];
    zox_tst_solar_suns = zox_get_children_by_id(world, zox_tst_solar_realm, suns, 4, zox_id(Sun));
    if (zox_tst_solar_suns) {
        zox_tst_solar_sunset = zox_getv(suns[0], SecondaryColorRGB);
    }
    return 1;
}

void zox_tst_zoxel_solar_check(ecs* world) {
    (void) world;
    const color_rgb s = zox_tst_solar_sunset, seeded = zoxel_sunset_color(1234);
    zox_tst_check(zox_tst_solar_suns == 1, "the realm generated twice has [%u] suns, not its one", zox_tst_solar_suns);
    zox_tst_check(s.r == seeded.r && s.g == seeded.g && s.b == seeded.b, "its sun's sunset [%i %i %i] isn't its seed's [%i %i %i]",
        s.r, s.g, s.b, seeded.r, seeded.g, seeded.b);
}

// tst: menu_music, zoxel's boot gives its game the menu music (menu_music_boot_event), playing
//  - the musics module's music_plays checks that music steps through its notes
//  - run: bash bsh/tst.sh menu_music
byte zox_tst_menu_music_ready(ecs* world) {
    zox_tst_waiting = "the game's menu music to play";
    const entity music = zox_valid(local_game) ? zox_get_link(world, local_game, MenuMusicLink) : 0;
    return zox_valid(music) && zox_getv(music, MusicEnabled);
}

void zox_tst_menu_music_check(ecs* world) {
    const entity music = zox_get_link(world, local_game, MenuMusicLink);
    zox_tst_check(local_music == music, "local_music isn't the game's menu music");
    zox_tst_check(zox_get_link(world, local_game, MusicPlayingLink) == music, "the game isn't playing its menu music");
    zox_tst_check(zox_has(music, MenuTheme) || menu_music_from_file, "the menu music isn't the menu theme");
}

void zox_tsts_zoxel(ecs* world) {
    zox_tsts_npc_clothes(world);
    zox_tsts_town_guards(world);
    zox_tsts_camera_mode_presses(world);
    zox_tsts_build_views(world);
    zox_tsts_zoxel_sky(world);
    zox_tsts_zoxel_maps(world);
    zox_tsts_zoxel_actions(world);
    zox_tsts_zoxel_characters(world);
    zox_tsts_zoxel_parts(world);
    zox_tsts_zoxel_huds(world);
    zox_tsts_zoxel_vodes(world);
    zox_tsts_zoxel_stats(world);
    zox_tsts_zoxel_dungeons(world);
    zox_tsts_zoxel_caves(world);
    zox_tsts_zoxel_terrains(world);
    zox_tsts_zoxel_towns(world);
    zox_tsts_zoxel_models(world);
    zox_tsts_zoxel_xr(world);
    zox_tsts_zoxel_blocks(world);
    zox_tsts_realm_generate(world);
    zox_tst_add("realm_biomes", zox_tst_realm_biomes_ready, zox_tst_realm_biomes_check, 60);
    zox_tst_set_app("realm_biomes");
    zox_tst_add("boot_menu", zox_tst_boot_menu_ready, zox_tst_boot_menu_check, 60);
    zox_tst_set_setup("boot_menu", NULL, 1);
    zox_tst_add("start_scene", zox_tst_boot_menu_ready, zox_tst_start_scene_check, 60);
    zox_tst_set_setup("start_scene", NULL, 1);
    zox_tst_set_game("start_scene");
    zox_tst_add("zoxel_solar", zox_tst_zoxel_solar_ready, zox_tst_zoxel_solar_check, 60);
    zox_tst_set_app("boot_menu");
    zox_tst_set_app("npc_clothes");
    zox_tst_set_app("zoxel_solar");
    zox_tst_add("menu_music", zox_tst_menu_music_ready, zox_tst_menu_music_check, 60);
    zox_tst_set_setup("menu_music", NULL, 1);
    zox_tst_set_app("menu_music");
    // these play the whole game, 10 to 40 seconds each, to check what the engine does: kept as game tests, out of every run
    //  and CI (2026-12-23), till each is a small test in its module and goes from here (doc/todo/refactors.md)
    static const char* play_tests[] = {
        "bed_respawn", "bed_wake_pad", "block_table", "bone_rebuild", "castbar",
        "chest_open", "chicken_head_views", "coop_billboards", "coop_respawn", "coop_saves", "drink_swing",
        "eat_swing", "far_respawn", "glow_relight", "guard_pitch", "head_camera", "held_block",
        "held_item", "held_sword", "held_view", "id_window", "load_lids", "mirror_hat", "pause_menu",
        "player_respawn", "sign_use", "skeleton_render", "statbars_hide", "town_enter", "town_homes", "town_maps",
        "town_maps_empty", "ui3_occlusion", 
    };
    for (uint i = 0; i < sizeof(play_tests) / sizeof(*play_tests); i++) {
        zox_tst_set_game(play_tests[i]);
    }
}
