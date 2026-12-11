static inline void zox_tst_respawn_fast_forward(ecs* world, entity player) {
    if (zox_getv(player, PlayerState) == zox_player_state_respawning && zox_getv(player, PlayerStateTimer)) {
        zox_setv(player, PlayerStateTimer, zox_current_time - 16);
    }
}

// a test with no players at all (a world, a ui fixture): set as its setup, zox_tst_set_setup(name, zox_tst_world_setup, 1)
void zox_tst_world_setup() {
    zox_is_players = 0;
}
