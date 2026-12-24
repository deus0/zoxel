// raises a character's arm to its guard (RaiseShoulder) as its action needs it, else it hangs and swings with the walk
//  - swinging, and guard_linger after (SwingStart, SwingSpeed); casting and cooling down, for a skill without a swing (a
//    shot comes from its hand: up by the end of its cast)
//  - in battle, an action picked: a player's InBattle, an npc's CombatState
//  - what it holds, in its own first person view: kept in sight, from outside the arm hangs with it
//  - tracked hands (IKHeld, XR's) as they were: up while an action's picked
#define guard_linger 2.0    // seconds up after a swing

static byte guard_in_battle(ecs* world, entity e) {
    if (zox_has(e, BattleTime)) {
        return zox_has(e, InBattle);
    }
    const byte combat = zox_has(e, CombatState) ? zox_getv(e, CombatState) : zox_combat_peace;
    return combat == zox_combat_trigger_battle || combat == zox_combat_enter_battle || combat == zox_combat_battle;
}

static byte guard_wanted(ecs* world, entity e, entity skeleton, entity action) {
    if (!zox_valid(action)) {
        return 0;
    }
    const entity shoulder = zox_get_link(world, skeleton, ShoulderBoneLink);
    const double start = zox_getv(skeleton, SwingStart);
    if ((zox_valid(shoulder) && zox_has(shoulder, IKHeld)) || guard_in_battle(world, e) ||
        (start && zox_current_time < start + zox_getv(skeleton, SwingSpeed) + guard_linger) ||
        (zox_has(action, WarmupAt) && zox_getv(action, WarmupAt)) ||
        (zox_has(action, CooldownAt) && zox_getv(action, CooldownAt))) {
        return 1;
    }
    float4 look;
    return zox_has(skeleton, HoldingItem) &&
        first_person_look(world, skeleton, zox_get_link(world, skeleton, HeadBoneLink), &look);
}

void action_guard_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ActiveAction);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ActiveAction, action);
        const entity skeleton = zox_get_link(world, e, SkeletonLink);
        if (zox_valid(skeleton) && zox_has(skeleton, RaiseShoulder)) {
            zox_getm(skeleton, RaiseShoulder)->value = guard_wanted(world, e, skeleton, action->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(action_guard_system);
