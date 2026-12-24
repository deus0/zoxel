#include "input.c"
#include "camera.c"

// we should just add dirty hook to the settings entities

// the start screen's cube: up in the menus, gone in a game (at the world's origin, Block Res 6 noise: 790k triangles
//  drawn every frame of a game, twice in VR, a third of a town's)
entity zoxel_start_cube = 0;
entity zoxel_app = 0;

static void zoxel_start_cube_spawn(ecs* world) {
    if (zox_valid(zoxel_start_cube) || !zox_valid(zoxel_app)) {
        return;
    }
    zoxel_start_cube = spawn_test_vox_at(world, float3_zero, quaternion_identity, zoxel_start_cube_scales);
    zox_set_parent(world, zoxel_start_cube, zoxel_app);
}

void app_initialize_zoxel(ecs* world, entity app) {
#ifdef zox_tests
    if (zox_tst_testing && (!zox_tst_selected || !zox_tst_selected->game)) {
        return;
    }
#endif
    zoxel_app = app;
    zoxel_start_cube_spawn(world);
}

// the game's state changed (its core Dirty): at boot, the start menu
void game_state_zoxel(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        if (state->value == zox_game_boot) {
            spawn_boot_menu(world);
        }
        // the screen faded to load a game: the cube goes; back in the menus (none) it's up again
        if (state->value == zox_game_load_faded && zox_valid(zoxel_start_cube)) {
            zox_delete(zoxel_start_cube);
            zoxel_start_cube = 0;
        } else if (state->value == zox_game_none) {
            zoxel_start_cube_spawn(world);
        }
    }
}

// the player's state changed (its core Dirty): the ui it plays with, its camera
static void player_ui_zoxel(iter* it) {
    player_state_each(it, player_state_crosshair);
    player_state_each(it, player_state_actionbar);
    player_state_each(it, player_state_touch_ui);
    player_state_each(it, player_state_stats_ui);
    player_state_each(it, player_state_quest_tracker);
    player_state_each(it, player_state_minimaps);
    player_state_each(it, player_state_camera);
}

static void app_initialize_zoxel_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        app_initialize_zoxel(world, it->entities[i]);
    }
}

void zox_events_zoxel(ecs* world) {
#ifdef zox_debug
    zox_on_add(zoxel_key_down_event, [in] inputs.DeviceButtonType, [none] inputs.KeyDown);
#endif
    zox_on_add(game_state_zoxel, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_ui_zoxel, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_on_add(camera_mode_zoxel_event, [none] zoxgame.ActionCameraMode, [none] inputs.KeyDown);
    zox_on_add(app_initialize_zoxel_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(character_music_event, [none] towns.InTown, [none] players.PlayerCharacter);
    zox_on_add(character_music_event, [none] towns.TownLeft, [none] players.PlayerCharacter);
    zox_on_add(character_music_event, [none] combat.InBattle, [none] players.PlayerCharacter);
    zox_on_add(character_music_event, [none] combat.BattleOver, [none] players.PlayerCharacter);
    zox_observer(realm_preview_theme_event, EcsOnSet, [in] core.Seed, [none] huds.MenuNewRealm);
    zox_on_add(main_menu_theme_event, [none] huds.MenuMain);
}
