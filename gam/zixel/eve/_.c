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

#define zixel_gravity 30.0f
#define zixel_view 14            // tiles, top to bottom

// a player spawned: stood on the hill in the world's middle, it falls and jumps
void player_state_zixel(iter* it) {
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
        const float2 size = { 0.5f, 0.95f };    // its picture's body, its arms left out
        const int2 chunks = zixel_chunks;
        const float2 edge = { chunks.x * chunk2_length * zixel_tile_scale - size.x, chunks.y * chunk2_length * zixel_tile_scale };
        const float ground = (zixel_height_at(zox_getv(realm, Seed), 0) + 1) * zixel_tile_scale;
        set_tile_body(world, character, terrain, (float2) { zixel_tile_scale / 2, ground + size.y / 2 }, size);
        set_character2_jumper(world, character, zixel_gravity);
        zox_setv(character, Bounds2D, edge);
        set_player2_view(world, e, terrain, zixel_view);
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
    zox_on_add(player_state_zixel, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
    zox_on_add(player_ui_zixel, [in] players.PlayerState, [none] players.Player2, [none] core.Dirty);
}
