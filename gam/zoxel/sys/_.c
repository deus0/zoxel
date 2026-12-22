#include "colors.c"
#include "models.c"
#include "shapes.c"
#include "stats.c"
#include "skills.c"
#include "items_blocks.c"
#include "body_parts.c"
#include "coins.c"
#include "equipment.c"
#include "potions.c"
#include "food.c"
#include "quests.c"
#include "dialogues.c"
#include "../blocks/_.c"   // its blocks, a file each (blocks/ins)
#include "characters.c"
#include "music.c"
#include "achievements.c"
#include "biomes.c"
#include "solar.c"

// A realm's steps (realm_generate_start), each its own: an observer adds its work tag as the realm starts generating,
//  its system ends it (src/_/fun/generate.c) and waits on what it reads by its query excludes
//  - a system ends its step first, merged with its spawns: no early continue leaves the realm generating
void zox_systems_zoxel(ecs *world) {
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
        food_generate_system,
        zoxp_spawn,
        [in] core.Seed,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] consumables.GenerateConsumables,
        [none] !stats.GenerateStats,
        [none] !blocks.GenerateBlocks
    );
    zox_on_add(realm_consumables_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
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
        quests_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] quests.GenerateQuests,
        [none] !consumables.GenerateConsumables,
        [none] !parts.GenerateGear,
        [none] !characters.GenerateCharacters
    );
    zox_on_add(realm_quests_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        dialogue_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] dialogues.GenerateDialogues,
        [none] !quests.GenerateQuests
    );
    zox_on_add(realm_dialogues_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        music_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] musics.GeneratePlaylists
    );
    zox_on_add(realm_music_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        achievement_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] achievements.GenerateAchievements
    );
    zox_on_add(realm_achievements_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        solar_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] sky.GenerateSuns
    );
    zox_on_add(realm_suns_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        biomes_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [out] biomes.BiomeLinks,
        [none] realms.Realm,
        [none] biomes.GenerateBiomes,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_biomes_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        realm_colors_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] colorz.GenerateTheme
    );
    zox_on_add(realm_theme_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        realm_style_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] ui.GenerateStyle,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_style_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        blocks_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] blocks.GenerateBlocks,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_blocks_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        biome_blocks_system,
        zoxp_spawn,
        [in] core.Seed,
        [out] biomes.BiomeSkyColor,
        [none] biomes.Biome,
        [none] core.Generate
    );
    zox_system_1(
        realm_shapes_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] shapes3.GenerateShapes
    );
    zox_on_add(realm_shapes_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    // BlocksDirty: its blocks and its biomes' made but not all in BlockLinks yet (blocks/sys/indexes.c)
    zox_system_1(
        items_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] blocks.BlockLinks,
        [none] realms.Realm,
        [none] items.GenerateBlockItems,
        [none] !blocks.GenerateBlocks,
        [none] !biomes.GenerateBiomes,
        [none] !blocks.BlocksDirty
    );
    zox_on_add(realm_block_items_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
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
    // Confirmed Crashes
    // Worlds
    zox_system_1(
        character3_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [out] characters3.CharactersChanceMax,
        [none] realms.Realm,
        [none] characters.GenerateCharacters,
        [none] !stats.GenerateStats,
        [none] !parts.GeneratePartGear
    );
    zox_on_add(realm_characters_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        character_npc_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [in] core.Seed,
        [out] parts.BodyDirty,
        [none] ai.Npc,
        [none] characters.Villager,
    );
}
