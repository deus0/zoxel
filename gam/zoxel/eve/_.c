#include "input.c"

// we should just add dirty hook to the settings entities

void app_initialize_zoxel(ecs* world, entity app) {
#ifdef zox_tests
    if (zox_tst_testing && (!zox_tst_selected || !zox_tst_selected->game)) {
        return;
    }
#endif
    entity e2 = spawn_test_vox_at(
        world,
        float3_zero,
        quaternion_identity,
        zoxel_start_cube_scales);
    zox_set_parent(world, e2, app);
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
    }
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
    zox_on_add(app_initialize_zoxel_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(town_music_entered, [none] towns.InTown, [none] players.PlayerCharacter);
    zox_on_add(town_music_left, [none] towns.TownLeft, [none] players.PlayerCharacter);
    zox_observer(realm_preview_theme_event, EcsOnSet, [in] core.Seed, [none] huds.MenuNewRealm);
    zox_on_add(main_menu_theme_event, [none] huds.MenuMain);
}
