// tst: npc_behaviours, an npc's behaviour from its combat (behaviour_system), fleeing away from its attacker (flee_system)
//  - bare npcs, no sight or bodies: in battle healthy, in battle hurt, in battle a coward (an attacker 5 away),
//      at peace after attacking (it wanders by default), at peace following, at peace idle
//  - a frame on: the healthy attacks (its first swing after observing, AttackAt), the hurt and the coward flee, the
//      calm wander again, the follower follows, at their behaviour's speeds
//  - a frame more: all but the idle move and turn; the coward's target is 4 away, level, away from its attacker
#include "play_dead.c"
#include "summon.c"
#include "home.c"
#include "sight.c"
#include "skill_choice.c"
#include "route.c"
enum { npc_healthy, npc_hurt, npc_coward, npc_calm, npc_follower, npc_idle, npc_count };
static entity zox_tst_npcs[npc_count], zox_tst_npc_attacker;
static int zox_tst_npc_frame;
static double zox_tst_npc_spawned;
static const struct { byte combat, behaviour, default_behaviour; float health; byte coward; } zox_tst_npc_fixtures[npc_count] = {
    { zox_combat_battle, zox_behaviour_wander, zox_behaviour_wander, 10, 0 },
    { zox_combat_battle, zox_behaviour_wander, zox_behaviour_wander, 2, 0 },
    { zox_combat_battle, zox_behaviour_wander, zox_behaviour_wander, 0, 1 },
    { zox_combat_peace, zox_behaviour_attack, zox_behaviour_wander, 0, 0 },
    { zox_combat_peace, zox_behaviour_follow, zox_behaviour_wander, 0, 0 },
    { zox_combat_peace, zox_behaviour_idle, zox_behaviour_idle, 0, 0 },
};
static const struct { byte behaviour; float speed; } zox_tst_npc_expected[npc_count] = {
    { zox_behaviour_attack, npc_speed_attack }, { zox_behaviour_flee, npc_speed_flee },
    { zox_behaviour_flee, npc_speed_flee }, { zox_behaviour_wander, npc_speed_peace },
    { zox_behaviour_follow, 0 }, { zox_behaviour_idle, 0 },
};

static void zox_tst_npc_spawn(ecs* world, int i) {
    const entity e = zox_new();
    zox_add(e, Npc);
    zox_setv(e, CombatState, zox_tst_npc_fixtures[i].combat);
    zox_setv(e, Behaviour, zox_tst_npc_fixtures[i].behaviour);
    zox_setv(e, DefaultBehaviour, zox_tst_npc_fixtures[i].default_behaviour);
    zox_setv(e, MoveForwards, 0);
    zox_setv(e, RotateTowards, 0);
    zox_setv(e, MoveSpeed, 0);
    zox_setv(e, AttackAt, 0);
    if (zox_tst_npc_fixtures[i].health) {
        const entity health = zox_new();
        zox_add(health, StatHealth);
        zox_setv(health, StatValue, zox_tst_npc_fixtures[i].health);
        zox_setv(health, StatValueMax, 10);
        zox_set_parent(world, health, e);
    }
    if (zox_tst_npc_fixtures[i].coward) {
        zox_add(e, Coward);
        zox_setv(e, Position3D, float3_zero);
        zox_setv(e, TargetPosition, float3_zero);
        zox_set_link(world, e, AttackerLink, zox_tst_npc_attacker);
    }
    zox_tst_npcs[i] = e;
}

static byte zox_tst_npc_behaviours_ready(ecs* world) {
    if (!zox_tst_npcs[0]) {
        zox_tst_npc_attacker = zox_new();
        zox_setv(zox_tst_npc_attacker, Position3D, ((float3) { 3, 0, 4 }));
        for (int i = 0; i < npc_count; i++) {
            zox_tst_npc_spawn(world, i);
        }
        zox_tst_npc_spawned = zox_current_time;
        return 0;
    }
    if (++zox_tst_npc_frame == 1) {
        for (int i = 0; i < npc_count; i++) {
            const entity e = zox_tst_npcs[i];
            const byte behaviour = zox_getv(e, Behaviour);
            zox_tst_check(behaviour == zox_tst_npc_expected[i].behaviour, "npc [%i]'s behaviour is [%i], not [%i]",
                i, behaviour, zox_tst_npc_expected[i].behaviour);
            zox_tst_check(zox_getv(e, MoveSpeed) == zox_tst_npc_expected[i].speed, "npc [%i]'s speed is [%.1f], not [%.1f]",
                i, zox_getv(e, MoveSpeed), zox_tst_npc_expected[i].speed);
        }
        const double attack_at = zox_getv(zox_tst_npcs[npc_healthy], AttackAt) - zox_tst_npc_spawned;
        zox_tst_check(attack_at > npc_observe_max - 0.5 && attack_at <= npc_observe_max + 0.5,
            "its first swing is [%.2fs] on, not after observing [%.1fs]", attack_at, npc_observe_max);
        return 0;
    }
    return 1;
}

static void zox_tst_npc_behaviours_check(ecs* world) {
    for (int i = 0; i < npc_count; i++) {
        const byte moves = i != npc_idle;
        zox_tst_check(zox_getv(zox_tst_npcs[i], MoveForwards) == moves && zox_getv(zox_tst_npcs[i], RotateTowards) == moves,
            "npc [%i] %s", i, moves ? "stood still" : "moved while idle");
    }
    const float3 target = zox_getv(zox_tst_npcs[npc_coward], TargetPosition);
    const float3 away = float3_normalize(float3_sub(float3_zero, zox_getv(zox_tst_npc_attacker, Position3D)));
    const float distance = float3_length(target);
    zox_tst_check(fabsf(distance - 4) < 0.01f && target.y == 0, "the coward's target [%.2f %.2f %.2f] isn't 4 away, level",
        target.x, target.y, target.z);
    zox_tst_check(float3_dot(float3_normalize(target), away) > 0.9f, "the coward's target [%.2f %.2f %.2f] isn't away from its attacker",
        target.x, target.y, target.z);
}

void zox_tsts_ai() {
    zox_tst_add("npc_route", zox_tst_route_ready, zox_tst_route_check, 10);
    zox_tst_set_setup("npc_route", NULL, 1);
    zox_tst_add("npc_behaviours", zox_tst_npc_behaviours_ready, zox_tst_npc_behaviours_check, 10);
    zox_tst_set_setup("npc_behaviours", NULL, 1);
    zox_tst_add("play_dead_aggro", zox_tst_play_dead_aggro_ready, zox_tst_play_dead_aggro_check, 10);
    zox_tst_set_setup("play_dead_aggro", NULL, 1);
    zox_tst_add("npc_sight", zox_tst_npc_sight_ready, zox_tst_npc_sight_check, 10);
    zox_tst_set_setup("npc_sight", NULL, 1);
    zox_tst_add("npc_home", zox_tst_npc_home_ready, zox_tst_npc_home_check, 10);
    zox_tst_set_setup("npc_home", NULL, 1);
    zox_tst_add("npc_skill_choice", zox_tst_npc_skill_choice_ready, zox_tst_npc_skill_choice_check, 10);
    zox_tst_set_setup("npc_skill_choice", NULL, 1);
    zox_tst_add("summon", zox_tst_summon_ready, zox_tst_summon_check, 10);
    zox_tst_set_setup("summon", NULL, 1);
}
