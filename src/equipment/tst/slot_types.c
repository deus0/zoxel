// tst: equip_slot_type, automatic equipment placement validates the slot's accepted type
static byte zox_tst_equip_slot_type_ready(ecs* world) {
    (void) world;
    return 1;
}

static entity zox_tst_equip_type_item(ecs* world, byte type) {
    const entity item = zox_new();
    zox_add(item, Item);
    zox_setv(item, SlotType, type);
    zox_make_prefab(item);
    return item;
}

static void zox_tst_equip_slot_type_check(ecs* world) {
    const entity character = zox_new();
    const entity slot = spawn_equip_slot(world, character, body_anchor_over, zox_slot_hat);
    zox_add(slot, HatSlot);
    const entity shirt = zox_tst_equip_type_item(world, zox_slot_shirt);
    zox_tst_check(!equip_item(world, character, character, zox_id(HatSlot), shirt),
        "automatic placement put a shirt in a hat slot");
    zox_tst_check(!zox_get_link(world, slot, DataLink), "the rejected shirt left data in the hat slot");
    const entity hat = zox_tst_equip_type_item(world, zox_slot_hat);
    zox_tst_check(equip_item(world, character, character, zox_id(HatSlot), hat),
        "automatic placement rejected a matching hat");
    const entity placed = zox_get_link(world, slot, DataLink);
    zox_tst_check(zox_valid(placed) && zox_getv(placed, SlotType) == zox_slot_hat,
        "the hat slot doesn't hold a hat after placement");
}

void zox_tsts_equipment_slot_types(ecs* world) {
    (void) world;
    zox_tst_add("equip_slot_type", zox_tst_equip_slot_type_ready, zox_tst_equip_slot_type_check, 10);
}
