#include "character.c"
#include "stats.c"

void zox_systems_equipment(ecs* world) {
    zox_system_1(
        character_player_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] players.PlayerCharacter,
        [none] !saves.Loaded     // a character its journal restored has its starting gifts
    );
    zox_system_1(
        character_restored_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] players.PlayerCharacter
    );
    // gear's stats on its wearer: equipped, taken off
    zox_observer(equip_stats_added, EcsOnAdd, [none] (slots.DataLink, *), [none] parts.EquipSlot);
    zox_observer(equip_stats_removed, EcsOnRemove, [none] (slots.DataLink, *), [none] parts.EquipSlot);
}
