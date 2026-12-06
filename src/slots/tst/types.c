// tst: slot_type_validation, typed slots accept only matching data; generic inventory slots accept any
static byte zox_tst_slot_type_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_slot_type_check(ecs* world) {
    const entity hand_slot = zox_new();
    const entity generic_slot = zox_new();
    const entity hand = zox_new();
    const entity arm = zox_new();
    const entity unknown = zox_new();
    zox_setv(hand_slot, SlotType, 6);
    zox_setv(hand, SlotType, 6);
    zox_setv(arm, SlotType, 5);
    zox_tst_check(can_place_in_slot(world, hand_slot, hand), "a hand can't go in its matching hand slot");
    zox_tst_check(!can_place_in_slot(world, hand_slot, arm), "an arm can go in a hand slot");
    zox_tst_check(!can_place_in_slot(world, hand_slot, unknown), "data without a type can go in a typed slot");
    zox_tst_check(can_place_in_slot(world, hand_slot, 0), "empty data can't leave or enter a slot");
    zox_tst_check(can_place_in_slot(world, generic_slot, hand), "a generic inventory slot rejects typed data");
    zox_tst_check(can_place_in_slot(world, generic_slot, unknown), "a generic inventory slot rejects untyped data");
    zox_tst_check(!can_place_in_slot(world, 0, hand), "an invalid slot accepted data");
}

void zox_tsts_slots(ecs* world) {
    (void) world;
    zox_tst_add("slot_type_validation", zox_tst_slot_type_ready, zox_tst_slot_type_check, 10);
}
