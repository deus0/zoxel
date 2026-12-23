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
        }
    }
}

// the player's state changed (its core Dirty): the ui it plays with
static void player_ui_zixel(iter* it) {
    player_state_each(it, player_state_touch_ui);
}

void zox_events_zixel(ecs* world) {
    zox_system_1(
        zixel_blocks_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] blocks.GenerateBlocks
    );
    zox_on_add(zixel_blocks_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_state_zixel, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_ui_zixel, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
}
