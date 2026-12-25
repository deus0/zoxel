// tst: skill_burn and aura_poison, what a skill puts on who it hits or touches (OnHitLinks), on bare characters (combat_fixture.c)
//  - skill_burn: a hit puts its burn on who it hit (skill_on_hit), flames (a streamer) with it: half a health a second for 5
//    seconds, then gone; one not hit keeps its health and has none
//  - aura_poison: an active aura poisons who's within its range, whose health drops, not one past it nor its user; out of
//    it the poison goes (skills/auras/sys)
//  - run: bash bsh/tst.sh skill_burn
#define zox_tst_dots_dt 0.05
static entity zox_tst_dots_user, zox_tst_dots_hit, zox_tst_dots_other;
static float zox_tst_dots_seconds;
static byte zox_tst_dots_flames, zox_tst_dots_stage, zox_tst_dots_wrong;

static entity zox_tst_dot_on(ecs* world, entity character) {
    return zox_get_child_by_id(world, character, zox_id(Dot));
}

static void zox_tst_dots_spawn(ecs* world, float hit, float other) {
    zox_tst_dots_user = zox_tst_combat_character(world, float3_zero, 10);
    zox_tst_dots_hit = zox_tst_combat_character(world, (float3) { hit, 0, 0 }, 10);
    zox_tst_dots_other = zox_tst_combat_character(world, (float3) { other, 0, 0 }, 10);
}

static byte zox_tst_skill_burn_ready(ecs* world) {
    zox_tst_step(zox_tst_dots_dt);
    if (!zox_tst_dots_user) {
        zox_tst_dots_spawn(world, 2, 4);
        const entity burn = spawn_realm_debuff(world, zox_new(), prefab_burn, "tst_burn", 0.5f, 1, 5, color_white);
        const entity skill = zox_new();
        zox_link(world, skill, OnHitLinks, burn);
        skill_on_hit(world, skill, zox_tst_dots_user, zox_tst_dots_hit);
        return 0;
    }
    zox_tst_waiting = "the burn to end";
    const entity burn = zox_tst_dot_on(world, zox_tst_dots_hit);
    zox_tst_dots_wrong |= zox_valid(zox_tst_dot_on(world, zox_tst_dots_other));
    if (!zox_valid(burn)) {
        return 1;
    }
    zox_tst_dots_flames |= zox_has(burn, Burn) && zox_valid(get_particle3_streamer(world, burn));
    zox_tst_dots_seconds += zox_tst_dots_dt;
    return zox_tst_dots_seconds > 8;
}

static void zox_tst_skill_burn_check(ecs* world) {
    const float health = zox_tst_combat_health(world, zox_tst_dots_hit);
    zox_log("[tst] [metric] skill_burn: [%.2f] seconds, health 10 to [%.2f], flames [%i]", zox_tst_dots_seconds, health, zox_tst_dots_flames);
    zox_tst_check(zox_tst_dots_flames, "who it hit had no burn with flames");
    zox_tst_check(fabsf(zox_tst_dots_seconds - 5) < 0.3f, "the burn lasted [%.2f] seconds, not 5", zox_tst_dots_seconds);
    zox_tst_check(fabsf(health - 7.5f) < 0.2f, "the burn took health to [%.2f], not 7.5", health);
    zox_tst_check(!zox_tst_dots_wrong && zox_tst_combat_health(world, zox_tst_dots_other) == 10, "one not hit was burnt");
}

static byte zox_tst_aura_poison_ready(ecs* world) {
    zox_tst_step(zox_tst_dots_dt);
    if (!zox_tst_dots_user) {
        zox_tst_dots_spawn(world, 1.5f, 6);
        const entity poison = spawn_realm_debuff(world, zox_new(), prefab_poison, "tst_poison", 1, 1, 0, color_green);
        const entity aura = spawn_user_skill(world, zox_tst_dots_user, prefab_skill_aura);
        zox_setv(aura, SkillDamage, 1);
        zox_setv(aura, SkillRange, 3);
        zox_link(world, aura, OnHitLinks, poison);
        zox_setv(aura, SkillActive, 1);
        return 0;
    }
    zox_tst_dots_seconds += zox_tst_dots_dt;
    const entity poison = zox_tst_dot_on(world, zox_tst_dots_hit);
    zox_tst_dots_wrong |= zox_valid(zox_tst_dot_on(world, zox_tst_dots_other)) || zox_valid(zox_tst_dot_on(world, zox_tst_dots_user));
    if (!zox_tst_dots_stage) {
        zox_tst_waiting = "one in the aura to be poisoned and hurt";
        if (zox_valid(poison) && zox_has(poison, Poison) && zox_tst_combat_health(world, zox_tst_dots_hit) < 9.5f) {
            zox_setv(zox_tst_dots_hit, Position3D, ((float3) { 6, 0, 0 }));
            zox_tst_dots_stage = 1;
        }
    } else {
        zox_tst_waiting = "its poison to go, out of the aura";
        if (!zox_valid(poison)) {
            zox_tst_dots_stage = 2;
            return 1;
        }
    }
    return zox_tst_dots_seconds > 5;
}

static void zox_tst_aura_poison_check(ecs* world) {
    zox_log("[tst] [metric] aura_poison: stage [%i] in [%.2f] seconds, health 10 to [%.2f]", zox_tst_dots_stage, zox_tst_dots_seconds,
        zox_tst_combat_health(world, zox_tst_dots_hit));
    zox_tst_check(zox_tst_dots_stage >= 1, "one in the aura wasn't poisoned and hurt");
    zox_tst_check(zox_tst_dots_stage != 1, "out of the aura its poison stayed");
    zox_tst_check(!zox_tst_dots_wrong && zox_tst_combat_health(world, zox_tst_dots_other) == 10, "the aura poisoned one past its range or its user");
}

static void zox_tsts_dots(void) {
    zox_tst_add("skill_burn", zox_tst_skill_burn_ready, zox_tst_skill_burn_check, 10);
    zox_tst_set_setup("skill_burn", NULL, 1);
    zox_tst_add("aura_poison", zox_tst_aura_poison_ready, zox_tst_aura_poison_check, 10);
    zox_tst_set_setup("aura_poison", NULL, 1);
}
