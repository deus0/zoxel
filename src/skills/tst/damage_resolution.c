static byte zox_tst_damage_resolution_ready(ecs* world) {
    const entity attacker = zox_tst_combat_character(world, float3_zero, 10);
    const entity defender = zox_tst_combat_character(world, float3_zero, 10);
    const entity damage_definition = zox_prefab_variant(world, prefab_stat_base);
    const entity defence_definition = zox_prefab_variant(world, prefab_stat_base);
    zox_set_link(world, damage_definition, StatDefenceLink, defence_definition);
    spawn_stat_base(world, defender, defence_definition, 3);
    const entity skill = spawn_user_skill(world, attacker, prefab_skill_melee);
    zox_set_link(world, skill, SkillDamageStat, damage_definition);

    zox_tst_check(damage_character(world, attacker, defender, skill, 2, float3_zero) &&
        zox_tst_combat_health(world, defender) == 10, "defence should absorb a smaller hit");
    zox_tst_check(damage_character(world, attacker, defender, skill, 7, float3_zero) &&
        zox_tst_combat_health(world, defender) == 6, "hit should apply damage minus the linked defence");
    zox_tst_check(zox_get_link(world, defender, AttackerLink) == attacker &&
        zox_getv(defender, CombatState) == zox_combat_trigger_battle, "resolved hit did not record combat attribution");
    zox_delete(skill);
    zox_tst_check(damage_character(world, attacker, defender, skill, 20, float3_zero) &&
        zox_tst_combat_health(world, defender) == 0, "hit with an expired skill should apply and clamp at zero");
    return 1;
}
