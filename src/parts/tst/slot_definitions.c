static int zox_tst_psd_stage;
static entity zox_tst_psd_bicep, zox_tst_psd_forearm, zox_tst_psd_slot, zox_tst_psd_user, zox_tst_psd_parent;

static byte zox_tst_part_slot_definitions_ready(ecs* world) {
    zox_tst_progress(zox_tst_psd_stage);
    if (zox_tst_psd_stage == 0) {
        zox_tst_psd_bicep = zox_new();
        zox_tst_psd_forearm = zox_new();
        zox_make_prefab(zox_tst_psd_bicep);
        zox_make_prefab(zox_tst_psd_forearm);
        zox_add(zox_tst_psd_bicep, BodyPart);
        zox_setv(zox_tst_psd_bicep, SlotType, zox_slot_lbicep);
        zox_setv(zox_tst_psd_bicep, SlotAnchor, body_anchor_bottom);
        zox_setv(zox_tst_psd_bicep, PartOffset, ((int3) { -1, 1, 0 }));
        spawn_part_slot_definition(world, zox_tst_psd_bicep, zox_tst_psd_forearm, zox_slot_lforearm, body_anchor_bottom,
            (int3) { 0, 1, 1 }, 0, part_side_left);
        spawn_part_slot_definition(world, zox_tst_psd_bicep, zox_tst_psd_forearm, zox_slot_rforearm, body_anchor_bottom,
            (int3) { 0, 1, 1 }, 0, part_side_right);
        zox_tst_psd_parent = zox_new();
        zox_tst_psd_slot = spawn_attach_slot(world, zox_tst_psd_parent, body_anchor_bottom);
        zox_add(zox_tst_psd_slot, BodySlot);
        zox_setv(zox_tst_psd_slot, SlotType, zox_slot_lbicep);
        zox_tst_psd_user = spawn_user_item_body(world, zox_tst_psd_parent, zox_tst_psd_bicep, zox_slot_lbicep);
        zox_set_link(world, zox_tst_psd_slot, DataLink, zox_tst_psd_user);
    } else if (zox_tst_psd_stage == 1) {
        zox_tst_check(zox_get_link(world, zox_tst_psd_user, PartDefinitionLink) == zox_tst_psd_bicep,
            "the user item lost its part definition link");
        part_slot_spawn_children(world, zox_tst_psd_slot, zox_tst_psd_user);
        entity children[8];
        const uint count = zox_get_children_by_id(world, zox_tst_psd_slot, children, 8, zox_id(Slot));
        zox_tst_check(count == 1, "a left bicep spawned [%u] forearm slots, expected only its left one", count);
        if (count == 1) {
            zox_tst_check(zox_getv(children[0], SlotType) == zox_slot_lforearm &&
                zox_getv(children[0], SlotAnchor) == body_anchor_bottom &&
                int3_equals(zox_getv(children[0], PartOffset), (int3) { 0, 1, 1 }),
                "the child slot didn't inherit its item-owned attachment definition");
            zox_tst_check(zox_get_link(world, children[0], PartDefinitionLink) == zox_tst_psd_forearm,
                "the child slot doesn't link the part it accepts");
        }
        zox_set_link(world, zox_tst_psd_slot, DataLink, 0);
    } else if (zox_tst_psd_stage == 2) {
        zox_tst_check(!zox_get_children_count(world, zox_tst_psd_slot), "removing a part left its child slots behind");
        zox_set_link(world, zox_tst_psd_slot, DataLink, zox_tst_psd_user);
    } else {
        zox_tst_check(zox_get_children_count(world, zox_tst_psd_slot) == 1,
            "reattaching the left bicep did not recreate only its left forearm slot");
        return 1;
    }
    zox_tst_psd_stage++;
    return 0;
}

static void zox_tst_part_slot_definitions_check(ecs* world) {
    (void) world;
    zox_delete(zox_tst_psd_user);
    zox_delete(zox_tst_psd_bicep);
    zox_delete(zox_tst_psd_forearm);
    zox_delete(zox_tst_psd_parent);
}

void zox_tsts_part_slot_definitions(ecs* world) {
    (void) world;
    zox_tst_add("part_slot_definitions", zox_tst_part_slot_definitions_ready, zox_tst_part_slot_definitions_check, 10);
}
