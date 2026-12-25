// tst: population, a region's npc density by its towns (fun/population.c)
//  - inside a town full (255), out in the wild the base, fading between over population_falloff blocks
//  - the busiest of two towns counts, no towns is the base everywhere
//  - spawn weights: towns mostly villagers and few monsters, the wild as each type's SpawnChance, animals the same
//  - spawn counts: the wild rolls some npcs a chunk (rounded by chance, it rounded down to 0), towns all, unknown all
//  - run: bash bsh/tst.sh population
// a chunk whose NpcSpawnZone just changed, its npcs not spawned or let go yet
static inline byte zox_tst_npc_zone_changing(ecs* world, entity chunk) {
    return zox_has(chunk, NpcSpawnZoneDirty) || zox_has(chunk, NpcSpawnZoneUpdate);
}

#include "npc_skeletons.c"
#include "spawn_locks.c"
#include "body_drops.c"
#include "dungeon_monsters.c"
#include "town_villagers.c"
#include "region_generate.c"
#include "block_vox_hits.c"
#include "furniture_rotation.c"
#include "quest_dialogue.c"
#include "dialogue_aim.c"
#include "npc_talk.c"
#include "visibility.c"
#include "find_quest.c"

#include "npc_attacks.c"
#include "monsters.c"
#include "npc_speed.c"

#include "npc_glance.c"

#include "npc_quests.c"
#include "quest_marker.c"
#include "settings.c"
#include "settings_apply.c"

#include "npcs_after_load.c"
#include "npc_wander.c"

#include "npc_stats.c"

#include "hit_sound_links.c"

#include "chest_weights.c"
#include "body_sim.c"
#include "body_joints.c"
#include "body_stairs.c"
#include "body_death.c"
#include "balance_fall.c"
#include "handling_world.c"
#include "ghost_body.c"

#include "links.c"
#include "stream_npcs.c"
#include "npc_kept.c"

byte zox_tst_population_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_population_check(ecs* world) {
    (void) world;
    const int2 centers[2] = { { 0, 0 }, { 200, 0 } };
    const byte2 sizes[2] = { { 20, 20 }, { 10, 10 } };
    zox_tst_check(population_at((int2) { 3, -4 }, centers, sizes, 1) == population_town, "inside a town isn't full");
    zox_tst_check(population_at((int2) { 500, 500 }, centers, sizes, 2) == population_base, "the wild isn't the base");
    zox_tst_check(population_at((int2) { 3, 3 }, centers, sizes, 0) == population_base, "no towns isn't the base");
    // fading away from the town's wall, never rising
    byte last = 255;
    int rising = 0;
    for (int x = 10; x < 10 + (int) population_falloff + 8; x++) {
        const byte p = population_at((int2) { x, 0 }, centers, sizes, 1);
        rising += p > last;
        last = p;
    }
    zox_tst_check(!rising, "population rose [%i] times walking away from a town", rising);
    zox_tst_check(last == population_base, "past the falloff it's [%i], not the base", last);
    // halfway out is between
    const byte half = population_at((int2) { 10 + (int) population_falloff / 2, 0 }, centers, sizes, 1);
    zox_tst_check(half > population_base && half < population_town, "halfway out is [%i]", half);
    // the busier of two towns counts
    zox_tst_check(population_at((int2) { 200, 0 }, centers, sizes, 2) == population_town, "the second town isn't full");
    // who spawns: villagers and animals busy towns, monsters keep to the wild (the realm: a villager 2, monsters 75,
    //  animals 20)
    zox_tst_check(population_town_share(population_base) == 0 && population_town_share(-1) == 0, "the wild or unknown is a town");
    zox_tst_check(population_town_share(population_town) == 1, "a town isn't all town");
    float wild[3], town[3];
    const byte chances[3] = { 2, 75, 20 };
    for (int i = 0; i < 3; i++) {
        wild[i] = npc_spawn_weight(chances[i], i == 0, i == 1, 0);
        town[i] = npc_spawn_weight(chances[i], i == 0, i == 1, 1);
    }
    const float wild_total = wild[0] + wild[1] + wild[2], town_total = town[0] + town[1] + town[2];
    zox_log("[tst] [metric] towns spawn villagers [%.0f%%] monsters [%.0f%%] animals [%.0f%%], the wild villagers [%.0f%%] monsters [%.0f%%]",
        100 * town[0] / town_total, 100 * town[1] / town_total, 100 * town[2] / town_total, 100 * wild[0] / wild_total,
        100 * wild[1] / wild_total);
    zox_tst_check(wild[0] == 2 && wild[1] == 75 && wild[2] == 20, "the wild doesn't roll as the spawn chances");
    zox_tst_check(town[0] / town_total > 0.3f, "towns spawn [%.0f%%] villagers, a good share should be", 100 * town[0] / town_total);
    zox_tst_check(town[1] == 0, "towns spawn [%.0f%%] monsters, none should", 100 * town[1] / town_total);
    zox_tst_check(town[2] > wild[2] && town[2] / town_total > 0.3f, "towns spawn [%.0f%%] animals, a good share should be",
        100 * town[2] / town_total);
    // the wild still spawns some: a chunk at the base population, over many seeds, rolls about rate * base / 255 npcs
    //  (rounded down it was 0 everywhere out of towns)
    int wild_npcs = 0, town_npcs = 0;
    for (uint seed = 1; seed <= 1000; seed++) {
        wild_npcs += npc_spawn_count(4, population_base, seed * 7919);
        town_npcs += npc_spawn_count(4, population_town, seed * 7919);
    }
    const float wild_expected = 4.0f * population_base / 255;
    zox_log("[tst] [metric] npcs a chunk at rate 4: the wild [%.2f] (expected [%.2f]), a town [%.2f]",
        wild_npcs / 1000.0f, wild_expected, town_npcs / 1000.0f);
    zox_tst_check(fabsf(wild_npcs / 1000.0f - wild_expected) < 0.1f, "the wild rolls [%.2f] npcs a chunk, not about [%.2f]",
        wild_npcs / 1000.0f, wild_expected);
    zox_tst_check(town_npcs == 4000, "a town rolls [%i] npcs over 1000 chunks, not all 4 each", town_npcs);
    zox_tst_check(npc_spawn_count(4, -1, 3) == 4, "an unknown population doesn't roll its whole rate");
}

void zox_tsts_npcs(ecs* world) {
    zox_tst_add("npc_far_hidden", zox_tst_npc_far_hidden_ready, zox_tst_npc_far_hidden_check, 30);
    zox_tst_set_setup("npc_far_hidden", NULL, 1);
    zox_tst_add("population", zox_tst_population_ready, zox_tst_population_check, 30);
    zox_tst_add("npc_spawn_locks", zox_tst_npc_spawn_locks_ready, zox_tst_npc_spawn_locks_check, 30);
    zox_tst_set_setup("npc_spawn_locks", NULL, 1);
    zox_tsts_links(world);
    zox_tsts_npc_attacks(world);
    zox_tsts_region_generate(world);
#ifndef zox_module_universe
    zox_tsts_settings_apply(world);
    zox_tsts_settings(world);
    zox_tsts_dialogue_aim(world);
    zox_tst_add("npc_talk", zox_tst_npc_talk_ready, zox_tst_npc_talk_check, 90);
    zox_tst_set_game("npc_talk");
    zox_tst_add("coop_npc_talk", zox_tst_npc_talk_ready, zox_tst_npc_talk_check, 90);
    zox_tst_set_game("coop_npc_talk");
    zox_tst_set_setup("coop_npc_talk", zox_tst_talk_coop_setup, 0);
    zox_tsts_monsters(world);
    zox_tsts_npc_speed(world);
    zox_tsts_npc_glance(world);
    zox_tsts_npc_quests(world);
    zox_tsts_quest_marker(world);
    zox_tsts_npcs_after_load(world);
    zox_tsts_npc_wander(world);
    zox_tsts_npc_skeletons(world);
    zox_tsts_body_drops(world);
    zox_tsts_dungeon_monsters(world);
    zox_tsts_town_villagers(world);
    zox_tsts_npc_stats(world);
    zox_tsts_hit_sound_links(world);
    zox_tsts_chest_weights(world);
    zox_tsts_body_sim(world);
    zox_tsts_body_joints(world);
    zox_tst_add("body_stairs", zox_tst_body_stairs_ready, zox_tst_body_stairs_check, 60);
    zox_tst_set_setup("body_stairs", NULL, 1);
    zox_tst_add("body_death", zox_tst_body_death_ready, zox_tst_body_death_check, 60);
    zox_tst_set_setup("body_death", NULL, 1);
    zox_tst_add("balance_fall", zox_tst_balance_fall_ready, zox_tst_balance_fall_check, 30);
    zox_tst_set_manual("balance_fall");
    zox_tst_set_setup("balance_fall", NULL, 1);
    zox_tst_add("handling_world", zox_tst_handling_world_ready, zox_tst_handling_world_check, 30);
    zox_tst_set_manual("handling_world");
    zox_tst_set_setup("handling_world", NULL, 1);
    zox_tst_add("ghost_body", zox_tst_ghost_body_ready, zox_tst_ghost_body_check, 60);
    zox_tst_set_setup("ghost_body", NULL, 1);
    zox_tsts_block_vox_hits(world);
    zox_tsts_furniture_rotation(world);
    zox_tsts_quest_dialogue(world);
    zox_tsts_find_quest(world);
    static const char* app_tests[] = {
        "npc_aura_poison", "balance_fall", "block_vox_hits", "body_drops", "body_death", "body_joints", "body_stairs", "body_sim", "chest_weights", "dialogue_aim", "dungeon_monsters", "find_quest", "furniture_rotation", "ghost_body", "handling_world", "hit_sound_links", "monster_sight",
        "npc_flee_hurt", "npc_glance", "npc_leash", "npc_quests", "npc_skeletons", "npc_skill_switch", "npc_speed",
        "npc_stats", "quest_dialogue", "quest_marker", "settings_apply", "settings_drag",
        "settings_load", "settings_spawn", "shoot_burn", "slime_pounce", "slime_tentacle", "slime_tentacle_wall",
        "town_villagers", "town_villagers_xr", "villager_guard",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
    zox_tsts_stream_npcs(world);
    zox_tst_set_args("stream_npcs", "--window 128x128");
    zox_tst_add("npc_kept", zox_tst_npc_kept_ready, zox_tst_npc_kept_check, 120);
    zox_tst_set_setup("npc_kept", zox_tst_world_setup, 1);
    zox_tst_set_app("stream_npcs");
    zox_tst_set_app("npc_kept");
#endif
}
