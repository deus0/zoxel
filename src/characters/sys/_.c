#include "models.c"
#include "shapes.c"
#include "stats.c"
#include "skills.c"
#include "body_parts.c"
#include "equipment.c"
#include "jelly.c"
#include "genes.c"
#include "characters.c"

void zox_systems_zoxel_characters(ecs* world) {
    zox_system_1(
        stats_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] stats.GenerateStats,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_stats_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        skills_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] skills.GenerateSkills,
        [none] !stats.GenerateStats
    );
    zox_on_add(realm_skills_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        realm_shapes_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] shapes3.GenerateShapes
    );
    zox_on_add(realm_shapes_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        bodys_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] parts.GenerateBodies,
        [none] !shapes3.GenerateShapes
    );
    zox_on_add(realm_bodies_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        equips_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] parts.GenerateGear,
        [none] !colorz.GenerateDyes,
        [none] !shapes3.GenerateShapes,
        [none] !stats.GenerateStats,
        [none] !blocks.GenerateBlocks,
        [none] !skills.GenerateSkills
    );
    zox_on_add(realm_gear_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        part_gear_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] parts.GeneratePartGear,
        [none] !shapes3.GenerateShapes,
        [none] !parts.GenerateBodies
    );
    zox_on_add(realm_part_gear_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        character3_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] characters.GenerateCharacters,
        [none] !stats.GenerateStats,
        [none] !parts.GenerateGear,
        [none] !parts.GeneratePartGear
    );
    zox_on_add(realm_characters_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        character_npc_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [in] core.Seed,
        [out] parts.BodyDirty,
        [none] ai.Npc || [none] npcs.NpcMade,     // one of ours, or a copy of another's in a room: that has no brain
        [none] characters.Villager,
        [none] !saves.Loaded     // one its journal restored wears what it had
    );
}
