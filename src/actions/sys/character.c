// Give new characters the starting skills defined by their realm.
void character_actions_spawn_system(iter* it) {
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
        const entity realm = zox_get_link(world, e, RealmLink);
        if (!zox_valid(realm)) {
            continue;
        }
        const entity actionbar = zox_get_child_by_id(world, e, zox_id(Actionbar));
        const entity starting_skill = zox_get_link(world, realm, StartingSkillLink);
        if (zox_valid(starting_skill)) {
            const entity e2 = spawn_user_skill(world, e, starting_skill);
            if (zox_valid(actionbar)) {
                entity slot = zox_get_empty_slot(world, actionbar);
                if (zox_valid(slot)) {
                    zox_set_link(world, slot, DataLink, e2);
                }
            }
        }
        // humanoid npcs shoot too, picking punch or shoot by their threat's distance (ai/fun/skills.c)
        if (zox_has(e, Villager)) {
            const entity skill = zox_get_link(world, realm, VillagerSkillLink);
            if (zox_valid(skill)) {
                spawn_user_skill(world, e, skill);
            }
        }
        // monsters (slimes) whip out a tentacle now and then
        if (zox_has(e, Monster)) {
            const entity skill = zox_get_link(world, realm, MonsterSkillLink);
            if (zox_valid(skill)) {
                spawn_user_skill(world, e, skill);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(character_actions_spawn_system);
