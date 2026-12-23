#include "realm.c"

// the game's state changed (its core Dirty): at boot the start menu, then the realm's ground
void game_state_zwarm(iter* it) {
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
                spawn_zwarm_ground(world, realm);
            }
        }
    }
}

#define zwarm_view 14           // tiles, top to bottom

// a player spawned: stood on open ground by the world's middle
void player_state_zwarm(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        const entity character = zox_get_link(world, e, CharacterLink);
        if (state->value != zox_player_state_play_trigger || !zox_valid(character) || zox_has(character, LastPosition2)) {
            continue;
        }
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity terrain = zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
        const float2 size = float2_single(zwarm_tile_scale * 0.8f);
        const int2 tile = zwarm_open_tile(zox_getv(realm, Seed));
        const float2 position = { (tile.x + 0.5f) * zwarm_tile_scale, (tile.y + 0.5f) * zwarm_tile_scale };
        set_tile_body(world, character, terrain, position, size);
        zox_setv(character, Scale1, zwarm_tile_scale * 1.5f);     // its picture, wider than its body
        zox_setv(character, Bounds2D, float2_single(zwarm_chunks * chunk2_length * zwarm_tile_scale - size.x));
        set_player2_view(world, e, terrain, zwarm_view);
    }
}

// the player's state changed (its core Dirty): the ui it plays with
static void player_ui_zwarm(iter* it) {
    player_state_each(it, player_state_touch_ui);
}

void zox_events_zwarm(ecs* world) {
    zox_system_1(
        zwarm_blocks_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] blocks.GenerateBlocks
    );
    zox_on_add(zwarm_blocks_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_on_add(game_state_zwarm, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_state_zwarm, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
    zox_on_add(player_ui_zwarm, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
}
