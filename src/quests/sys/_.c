#include "character.c"
#include "dialogue.c"
#include "marker.c"
#include "map_marker.c"
#include "handin.c"

void zox_systems_quests(ecs* world) {
    zox_system_immediate(quest_handin_system, zoxp_writable, 0);
    zox_disable(zox_id(quest_handin_system));
    zox_system_1(
        character_player_quests_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [none] characters.Character,
        [none] players.PlayerCharacter,
        [none] !saves.Loaded     // a character its journal restored has its starting gifts
    );
    zox_system_1(
        character_dialogue_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [none] characters.Character,
    );
    zox_system_1(
        marker_spawn_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [none] characters.Character,
    );
    zox_system_1(
        map_quest_marker_system,
        zoxp_spawn,
        [in] layouts.Layer,
        [none] maps.MapMarker,
    );
}
