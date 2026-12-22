static byte zox_tst_action_realm_skills_ready(ecs* world) {
    entity characters[2];
    entity skills[2];
    for (int i = 0; i < 2; i++) {
        const entity realm = zox_new();
        skills[i] = zox_prefab_variant(world, prefab_skill_melee);
        zox_set_parent(world, skills[i], realm);
        zox_set_link(world, realm, StartingSkillLink, skills[i]);
        characters[i] = zox_new();
        zox_add(characters[i], Character);
        zox_set_link(world, characters[i], RealmLink, realm);
        zox_setv(characters[i], GenerateCharacter, zox_dirty_active);
    }
    zox_run(world, zox_id(character_actions_spawn_system));

    for (int i = 0; i < 2; i++) {
        const entity skill = zox_get_child_by_id(world, characters[i], zox_id(Skill));
        zox_tst_check(zox_valid(skill) && zox_get_prefab(world, skill) == skills[i],
            "character [%i] did not instance its own realm's starting skill", i);
    }
    return 1;
}
