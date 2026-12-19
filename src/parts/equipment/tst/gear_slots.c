// tst: gear_slots, a part's gear slot definitions spawn on the slot it's attached to, each kind's tag on its own, and
//  a piece of each kind goes in its own slot, not another's
//  - a fixture part a gear kind, a definition on it (as a game's body data makes them), no realm or body
#define zox_tst_gear_kinds 11
static int zox_tst_gear_stage;
static entity zox_tst_gear_parent, zox_tst_gear_parts[zox_tst_gear_kinds], zox_tst_gear_pieces[zox_tst_gear_kinds],
    zox_tst_gear_slots[zox_tst_gear_kinds];

static const byte zox_tst_gear_types[zox_tst_gear_kinds] = { zox_slot_hat, zox_slot_shirt, zox_slot_armour,
    zox_slot_shorts, zox_slot_shoes, zox_slot_shoulder_guard, zox_slot_gloves, zox_slot_leg_guard, zox_slot_arm_guard, zox_slot_bracer,
    zox_slot_thigh_guard };

static entity zox_tst_gear_tag(ecs* world, byte i) {
    const entity tags[zox_tst_gear_kinds] = { zox_id(HatSlot), zox_id(ShirtSlot), zox_id(ArmourSlot),
        zox_id(ShortsSlot), zox_id(ShoeSlot), zox_id(ShoulderGuardSlot), zox_id(GloveSlot), zox_id(LegGuardSlot),
        zox_id(ArmGuardSlot), zox_id(BracerSlot), zox_id(ThighGuardSlot) };
    return tags[i];
}

static entity zox_tst_gear_prefab(ecs* world, byte type) {
    const entity e = zox_new();
    zox_add(e, Item);
    zox_setv(e, SlotType, type);
    zox_make_prefab(e);
    return e;
}

static byte zox_tst_gear_slots_ready(ecs* world) {
    zox_tst_progress(zox_tst_gear_stage);
    if (zox_tst_gear_stage == 0) {
        zox_tst_gear_parent = zox_new();
        for (byte i = 0; i < zox_tst_gear_kinds; i++) {
            const entity part = zox_tst_gear_parts[i] = zox_tst_gear_prefab(world, zox_slot_lhand);
            zox_add(part, BodyPart);
            // a body slot under it too: only the gear spawns
            spawn_part_slot_definition(world, part, 0, zox_slot_lforearm, body_anchor_bottom, int3_zero, 0, part_side_any);
            zox_add_id(spawn_part_slot_definition(world, part, 0, zox_tst_gear_types[i], body_anchor_over, int3_zero, 1,
                part_side_any), zox_tst_gear_tag(world, i));
            // the other side's gear isn't this side's
            spawn_part_slot_definition(world, part, 0, zox_tst_gear_types[i], body_anchor_over, int3_zero, 1,
                part_side_right);
            zox_tst_gear_pieces[i] = zox_tst_gear_prefab(world, zox_tst_gear_types[i]);
        }
    } else if (zox_tst_gear_stage == 1) {
        for (byte i = 0; i < zox_tst_gear_kinds; i++) {
            const entity slot = spawn_attach_slot(world, zox_tst_gear_parent, body_anchor_bottom);
            zox_add(slot, BodySlot);
            zox_setv(slot, SlotType, zox_slot_lhand);
            const byte spawned = part_slot_spawn_gear(world, slot, zox_tst_gear_parts[i], part_side_left);
            zox_tst_check(spawned == 1, "part [%i]'s left slot spawned [%i] gear slots, expected 1", i, spawned);
            zox_tst_gear_slots[i] = slot;
        }
    } else if (zox_tst_gear_stage == 2) {
        for (byte i = 0; i < zox_tst_gear_kinds; i++) {
            entity_array_d* gear = get_equip_slots_in_children(world, zox_tst_gear_slots[i], zox_tst_gear_tag(world, i));
            zox_tst_check(gear->size == 1, "kind [%i] has [%zu] tagged slots, expected 1", i, gear->size);
            if (gear->size == 1) {
                zox_tst_check(zox_getv(gear->data[0], SlotType) == zox_tst_gear_types[i] &&
                    zox_getv(gear->data[0], SlotAnchor) == body_anchor_over, "kind [%i]'s slot isn't its type worn over", i);
            }
            dispose_entity_array_d(gear);
            // antithesis: the next kind's piece doesn't go in it, its own does
            const entity wrong = zox_tst_gear_pieces[(i + 1) % zox_tst_gear_kinds];
            zox_tst_check(!equip_item(world, zox_tst_gear_parent, zox_tst_gear_slots[i], zox_tst_gear_tag(world, i), wrong),
                "kind [%i]'s slot took another kind's piece", i);
            zox_tst_check(equip_item(world, zox_tst_gear_parent, zox_tst_gear_slots[i], zox_tst_gear_tag(world, i),
                zox_tst_gear_pieces[i]), "kind [%i]'s slot rejected its own piece", i);
        }
    } else {
        for (byte i = 0; i < zox_tst_gear_kinds; i++) {
            const entity gear = get_equip_slot_in_children(world, zox_tst_gear_slots[i], zox_tst_gear_tag(world, i));
            const entity data = gear ? zox_get_link(world, gear, DataLink) : 0;
            zox_tst_check(zox_valid(data) && zox_getv(data, SlotType) == zox_tst_gear_types[i],
                "kind [%i]'s slot doesn't hold its piece", i);
        }
        return 1;
    }
    zox_tst_gear_stage++;
    return 0;
}

static void zox_tst_gear_slots_check(ecs* world) {
    zox_delete(zox_tst_gear_parent);
    for (byte i = 0; i < zox_tst_gear_kinds; i++) {
        zox_delete(zox_tst_gear_parts[i]);
        zox_delete(zox_tst_gear_pieces[i]);
    }
}

void zox_tsts_gear_slots(ecs* world) {
    (void) world;
    zox_tst_add("gear_slots", zox_tst_gear_slots_ready, zox_tst_gear_slots_check, 10);
}
