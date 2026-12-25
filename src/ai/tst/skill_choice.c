// tst: npc_skill_choice, an npc's skill for how far its threat is (npc_choose_skill, ai/fun/skills.c)
//  - a bare npc with a shot (its reach 1 to 10) and a harder punch (0 to 2.5): 6 away it shoots, beside it it punches, past
//    both it's the shot's (the nearest reach)
//  - its punch cooling down: the shot
//  - run: bash bsh/tst.sh npc_skill_choice
static entity zox_tst_choice_skill(ecs* world, entity npc, float2 reach, float damage) {
    const entity e = zox_new();
    zox_add(e, Skill);
    zox_setv(e, SkillReach, reach);
    zox_setv(e, SkillDamage, damage);
    zox_setv(e, SkillDamageMax, damage);
    zox_setv(e, SkillCost, 0);
    zox_setv(e, CooldownState, 0);
    zox_set_parent(world, e, npc);
    return e;
}

static byte zox_tst_npc_skill_choice_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_npc_skill_choice_check(ecs* world) {
    const entity npc = zox_new();
    const entity shot = zox_tst_choice_skill(world, npc, (float2) { 1, 10 }, 1), punch = zox_tst_choice_skill(world, npc, (float2) { 0, 2.5f }, 3);
    zox_tst_check(npc_choose_skill(world, npc, punch, 6) == shot, "6 away it didn't shoot");
    zox_tst_check(npc_choose_skill(world, npc, shot, 0.5f) == punch, "beside it it didn't punch");
    zox_tst_check(npc_choose_skill(world, npc, shot, 2) == punch, "in reach of both it didn't pick the harder");
    zox_tst_check(npc_choose_skill(world, npc, punch, 20) == shot, "past both it didn't pick the nearest reach");
    zox_setv(punch, CooldownState, 1);
    zox_tst_check(npc_choose_skill(world, npc, punch, 2) == shot, "its punch cooling down it didn't shoot");
    zox_delete(npc);
}
