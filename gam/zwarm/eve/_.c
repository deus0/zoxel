#include "realm.c"

#define zwarm_camera_height 2.0f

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

// a player's in the world: its camera high enough to see what's coming
void player_state_zwarm(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        const entity camera = zox_get_link(world, e, CameraLink);
        if (state->value == zox_player_state_playing && zox_valid(camera)) {
            float3 at = zox_getv(camera, Position3D);
            at.z = zwarm_camera_height;
            zox_setv(camera, Position3D, at);
        }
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
