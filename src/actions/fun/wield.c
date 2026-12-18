// Wielding: a weapon (a sword) is worn on its user's back, its skill (WieldSkill: a slash) on the action bar
//  - its skill picked, the hand reaches over the shoulder and draws it (bones zox_swing_draw, its mark the grab): its
//    back slot is SlotDrawn, the weapon held in the hand, its skill used only once it's there (sys/activate.c)
//  - another picked, the hand puts it back the same way (an item picked: back at once, the hand free for it)
//  - its draw's time the weapon's WarmupTime

// a weapon's skill, its own or its kind's (a user's item is an instance of the realm's)
static inline entity wield_skill_of(ecs* world, entity weapon) {
    if (!zox_valid(weapon)) {
        return 0;
    }
    const entity skill = zox_get_link(world, weapon, WieldSkill);
    const entity kind = zox_get_prefab(world, weapon);
    return zox_valid(skill) ? skill : zox_valid(kind) ? zox_get_link(world, kind, WieldSkill) : 0;
}

// a character's weapon worn on its back (a BackSlot's item with a skill), its slot in slot; 0 none
static inline entity wield_weapon(ecs* world, entity character, entity* slot) {
    *slot = 0;
    const entity body = zox_get_child_by_id(world, character, zox_id(Body));
    if (!zox_valid(body)) {
        return 0;
    }
    entity backs[4];
    const uint count = get_equip_slots_in_children(world, body, zox_id(BackSlot), backs, 4);
    for (uint b = 0; b < count; b++) {
        const entity item = zox_get_link(world, backs[b], DataLink);
        if (zox_valid(wield_skill_of(world, item))) {
            *slot = backs[b];
            return item;
        }
    }
    return 0;
}

// its skill's the action picked
static inline byte wield_picked(ecs* world, entity weapon, entity action) {
    const entity skill = wield_skill_of(world, weapon);
    return zox_valid(skill) && zox_valid(action) && (action == skill || zox_get_prefab(world, action) == skill);
}

// its hand's still on the way to the back's hilt (its mark not reached: past it, a new reach can begin)
static inline byte wield_drawing(ecs* world, entity character) {
    const entity skeleton = get_skeleton(world, character);
    return zox_valid(skeleton) && zox_getv(skeleton, SwingKind) == zox_swing_draw && !zox_getv(skeleton, SwingMark) &&
        zox_current_time - zox_getv(skeleton, SwingStart) < zox_getv(skeleton, SwingSpeed);
}

// its draw (or put back) begun: the hand over the shoulder
static inline void wield_reach(ecs* world, entity character, entity weapon, entity action) {
    const float time = zox_has(weapon, WarmupTime) ? zox_getv(weapon, WarmupTime) : 0.6f;
    skeleton_swing_begin(world, character, action, zox_current_time, time > 0 ? time : 0.6f, zox_swing_draw,
        float3_zero);
}
