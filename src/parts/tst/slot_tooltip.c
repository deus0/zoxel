// tst: slot_tooltip, an empty body part slot's frame names the part that goes there
//  - its TooltipText is its slot's name (spawn_body_slot), the ui says Empty and it (tst parts_tabs, the whole path)
//  - run: bash bsh/tst.sh slot_tooltip
static entity zox_tst_slot_tooltip_parent, zox_tst_slot_tooltip_head, zox_tst_slot_tooltip_hand;

static byte zox_tst_slot_tooltip_ready(ecs* world) {
    static int stage = 0;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_slot_tooltip_parent = zox_new();
        zox_tst_slot_tooltip_head = spawn_body_slot(world, zox_tst_slot_tooltip_parent, body_anchor_top, zox_slot_head);
        zox_tst_slot_tooltip_hand = spawn_body_slot(world, zox_tst_slot_tooltip_parent, body_anchor_bottom, zox_slot_lhand);
        stage++;
        return 0;
    }
    const entity slots[2] = { zox_tst_slot_tooltip_head, zox_tst_slot_tooltip_hand };
    for (byte i = 0; i < 2; i++) {
        const entity slot = slots[i];
        zox_tst_check(!zox_get_link(world, slot, DataLink), "the fixture's slot is not empty");
        zox_tst_check(zox_has(slot, TooltipText) && zox_getv(slot, TooltipText) &&
            !strcmp(zox_getv(slot, TooltipText), slot_type_name(zox_getv(slot, SlotType))),
            "an empty %s slot's tooltip does not name its part", slot_type_name(zox_getv(slot, SlotType)));
    }
    return 1;
}

static void zox_tst_slot_tooltip_check(ecs* world) {
    (void) world;
    zox_delete(zox_tst_slot_tooltip_parent);
}

void zox_tsts_slot_tooltip(ecs* world) {
    (void) world;
    zox_tst_add("slot_tooltip", zox_tst_slot_tooltip_ready, zox_tst_slot_tooltip_check, 10);
}