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
    // the player character's journal, writable, at the frame's end after saves' identify: load, unload (frees a
    //  respawn's file), then bind its new character
    zox_system_immediate(
        character_journal_system,
        zoxp_writable,
        0
    );
    zox_disable(zox_id(character_journal_system));
    // one that asks can be disabled (quit before its chunk is in)
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] controllers3.CharacterJournalLoad);
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] controllers3.CharacterJournalUnload);
    zox_observe_disabled(character_journal_asked, EcsOnAdd, [none] controllers3.CharacterJournalBind);
    zox_on_add(player3_respawn_event, [in] players.PlayerState, [none] players.Player3, [none] core.Dirty);
}

