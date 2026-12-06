static inline void zox_tst_respawn_fast_forward(ecs* world, entity player) {
    if (zox_getv(player, PlayerState) == zox_player_state_respawning && zox_getv(player, PlayerStateTimer)) {
        zox_setv(player, PlayerStateTimer, zox_current_time - 16);
    }
}

#include "cameras.c"

void zox_tsts_players(ecs* world) {
#ifndef zox_module_universe
    zox_tsts_player_cameras();
#endif
}
