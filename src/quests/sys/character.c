extern void track_quest(ecs*, entity, entity);
void character_player_quests_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateCharacter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateCharacter, state);
        if (state->value != zox_dirty_active) {
            continue;
        }
        entity realm = zox_get_link(world, e, RealmLink);
        if (!zox_valid(realm)) {
            zox_loge("[player_quests] Invalid [realm]");
            continue;
        }
        const entity player_start_quest = zox_get_link(world, realm, StartingQuestLink);
        if (!zox_valid(player_start_quest)) {
            continue;
        }
        //  TODO: Go through quest objectives, if Slay objective, add to characters SlayEvent component, storing entity and function
        // TODO: When character slay, itll check objective inside the hook function, did player kill slime? itll compare the character with objective data
        // tracked from the start (the tracker spawns with play, from QuestTracked)
        track_quest(
            world,
            e,
            spawn_quest_doing(
                world,
                e,
                player_start_quest));
    }
    zox_sys_on_end();
} zoxd_system(character_player_quests_system);
