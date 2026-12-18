#include "respawn.c"
#include "pause.c"
#include "town_placer.c"
#include "character_spawner.c"
#include "character_journal.c"

void zox_systems_controllers3_game(ecs *world) {
    zox_system(
        player_town_finder_system,
        zoxp_update,
        [out] players.PlayerState,
        [out] players.PlayerStateDirty,
        [none] players.Player3
    );
    zox_system(
        player_pause_system,
        zoxp_update,
        [in] players.PlayerState,
        [in] players.PlayerStateDirty,
        [none] players.Player
    );
    zox_system_1(
        player_begin_system,
        zoxp_spawn,
        [out] players.PlayerState,
        [out] players.PlayerStateDirty,
        [none] players.Player3
    );
    zox_system(
        player3_respawn_system,
        zoxp_update,
        [out] players.PlayerStateDirty,
        [out] players.PlayerState,
        [none] players.Player
    );
    // the player character's journal, writable at the save phase (after saves' identify): unload frees a
    //  respawn's file before its new character binds it
    zox_system_immediate(
        character_journal_load_system,
        zoxp_save,
        0
    );
    zox_system_immediate(
        character_journal_unload_system,
        zoxp_save,
        0
    );
    zox_system_immediate(
        character_journal_bind_system,
        zoxp_save,
        0
    );
    zox_on_add(player3_respawn_event, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}

