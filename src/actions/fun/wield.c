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
    entity_array_d* backs = get_equip_slots_in_children(world, body, zox_id(BackSlot));
    entity worn = 0;
    for (size_t b = 0; b < backs->size && !worn; b++) {
        const entity item = zox_get_link(world, backs->data[b], DataLink);
        if (zox_valid(wield_skill_of(world, item))) {
            *slot = backs->data[b];
            worn = item;
        }
    }
    dispose_entity_array_d(backs);
    return worn;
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

// its grip on the back, in its chest's rest space (the reach's target, bones/ik/sys/swing.c swing_reach_body): its
//  back slot's place in the body's voxels (PartPosition, PartSize, kept while it's drawn), up its middle by its own
//  offset (hung flipped, its grip above its middle), in the skeleton's space as bones are (parts/sys/bones.c
//  part_bone_spawn), from the chest's pivot; 0 if it's not known (a pose's reach instead)
static inline float3 wield_grip(ecs* world, entity character, entity back, entity weapon) {
    const entity skeleton = zox_get_link(world, character, SkeletonLink);
    const BoneLinks* bones = zox_valid(skeleton) && zox_has(skeleton, BoneLinks) ? zox_get(skeleton, BoneLinks) : NULL;
    if (!bones || !bones->length || !zox_has(character, BodySize) || !zox_has(back, PartPosition)) {
        return float3_zero;
    }
    const float scale = zox_getv(character, BlockScale);
    const float3 half = float3_scale(byte3_to_float3(zox_getv(character, BodySize)), scale * 0.5f);
    const float3 corner = byte3_to_float3(zox_getv(back, PartPosition));
    const float3 size = byte3_to_float3(zox_getv(back, PartSize));
    const entity kind = zox_get_prefab(world, weapon);
    const int3 own = zox_has(weapon, ItemOffset) ? zox_getv(weapon, ItemOffset) :
        (zox_valid(kind) && zox_has(kind, ItemOffset) ? zox_getv(kind, ItemOffset) : int3_zero);
    const float up = (float) abs(gear_blueprint_to_body(own.y));
    const float3 voxel = { corner.x + size.x * 0.5f, corner.y + size.y * 0.5f + up, corner.z + size.z * 0.5f };
    const float3 grip = float3_sub(float3_scale(voxel, scale), half);
    return float3_sub(grip, zox_getv(bones->value[0], BonePosition));
}

// its draw (or put back) begun: the hand over the shoulder to its grip
static inline void wield_reach(ecs* world, entity character, entity weapon, entity action) {
    const float time = zox_has(weapon, WarmupTime) ? zox_getv(weapon, WarmupTime) : 0.6f;
    entity back = 0;
    wield_weapon(world, character, &back);
    skeleton_swing_begin(world, character, action, zox_current_time, time > 0 ? time : 0.6f, zox_swing_draw,
        wield_grip(world, character, back, weapon));
}
