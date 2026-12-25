// the game's tests: what plays the game, the player (controllers/tst) or the whole of it, by the module it tests
#include "actions/_.c"
#include "huds/_.c"
#include "xr/_.c"
#include "camera_mode_presses.c"
#include "build_views.c"
#include "realm_generate.c"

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

// the start cube is there with no menu realm
void zox_tst_start_scene_setup() {
    zoxel_menu_realm = 0;
}

void zox_tst_start_scene_check(ecs* world) {
    entity models[4];
    const int scene_models = zox_get_children_by_id(world, main_app, models, 4, zox_id(VoxMesh));
    zox_tst_check(scene_models == 1, "the game booted with [%i] start scene vox models, expected one", scene_models);
}

void zox_tsts_zoxel(ecs* world) {
    zox_tsts_camera_mode_presses(world);
    zox_tsts_build_views(world);
    zox_tsts_zoxel_actions(world);
    zox_tsts_zoxel_huds(world);
    zox_tsts_zoxel_xr(world);
    zox_tsts_realm_generate(world);
    zox_tst_add("boot_menu", zox_tst_boot_menu_ready, zox_tst_boot_menu_check, 60);
    zox_tst_set_setup("boot_menu", NULL, 1);
    zox_tst_add("start_scene", zox_tst_boot_menu_ready, zox_tst_start_scene_check, 60);
    zox_tst_set_setup("start_scene", zox_tst_start_scene_setup, 1);
    zox_tst_set_game("start_scene");
    zox_tst_set_app("boot_menu");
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
