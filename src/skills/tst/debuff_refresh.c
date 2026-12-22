static byte zox_tst_debuff_refresh_ready(ecs* world) {
    const entity target = zox_new();
    const entity skill = zox_new();
    const entity effect = zox_new();
    zox_make_prefab(effect);
    zox_add(effect, Dot);
    zox_setv(effect, DamageTime, 8);
    zox_link(world, skill, OnHitLinks, effect);

    // Every filler shares the tracked instance's table and precedes it.
    const entity other_skill = zox_new();
    for (int i = 0; i < 40; i++) {
        spawn_debuff(world, effect, target, target, other_skill);
    }
    const entity tracked = spawn_debuff(world, effect, target, target, skill);
    zox_setv(tracked, DestroyInTime, 1);
    skill_on_hit(world, skill, target, target);
    zox_tst_check(zox_getv(tracked, DestroyInTime) == 8, "existing debuff duration was not refreshed");

    int matches = 0;
    iter children = zox_children(world, target);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            matches += zox_get_link(world, children.entities[i], Skill) == skill;
        }
    }
    zox_tst_check(matches == 1, "expected one debuff for the skill, got [%i]", matches);
    return 1;
}

static void zox_tsts_debuff_refresh(void) {
    zox_tst_add("debuff_refresh", zox_tst_debuff_refresh_ready, NULL, 10);
    zox_tst_set_setup("debuff_refresh", NULL, 1);
}
