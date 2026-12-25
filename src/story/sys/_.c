#include "quests.c"
#include "dialogues.c"
#include "achievements.c"

void zox_systems_zoxel_story(ecs* world) {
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
        achievement_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] achievements.GenerateAchievements
    );
    zox_on_add(realm_achievements_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
}
