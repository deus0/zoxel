#include "realm.c"

// the game's state changed (its core Dirty): at boot, the start menu
void game_state_zixel(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GameState, state);
        if (state->value == zox_game_boot) {
            spawn_boot_menu(world);
        } else if (state->value == zox_game_terrain_spawn) {
            const entity realm = zox_get_link(world, e, RealmLink);
            if (zox_valid(realm) && !zox_get_child_by_id(world, realm, zox_id(Chunk2Parent))) {
                spawn_zixel_terrain(world, realm);
            }
        } else if (state->value == zox_game_state_the_clean) {
            world_grid2D = 0;
        }
    }
}

void zox_events_zixel(ecs* world) {
    zox_observer(zixel_realm_generation_event, EcsOnSet, [in] realms.GenerateRealm, [none] realms.Realm);
    zox_on_add(game_state_zixel, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
