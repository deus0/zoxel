// tst: spare_clothes, a new player's character has the realm's second hat and shirt in its inventory, the first ones worn
//  (character_player_equips_system)
//  - bare: a realm of two hats, two shirts, shorts and shoes, a character with a body of a slot each and a 4 slot inventory
//  - was: the spares were skipped when their slot was there
#define zox_tst_sc_pieces 6
#define zox_tst_sc_worn 4
static entity zox_tst_sc_items[zox_tst_sc_pieces], zox_tst_sc_slots[zox_tst_sc_worn], zox_tst_sc_inventory;
static int zox_tst_sc_frames;

static byte zox_tst_spare_clothes_ready(ecs* world) {
    if (++zox_tst_sc_frames == 1) {
        const byte types[zox_tst_sc_pieces] = { zox_slot_hat, zox_slot_shirt, zox_slot_shorts, zox_slot_shoes, zox_slot_hat, zox_slot_shirt };
        const entity kinds[zox_tst_sc_pieces] = { zox_id(Hat), zox_id(Shirt), zox_id(Shorts), zox_id(Shoes), zox_id(Hat), zox_id(Shirt) };
        const entity tags[zox_tst_sc_worn] = { zox_id(HatSlot), zox_id(ShirtSlot), zox_id(ShortsSlot), zox_id(ShoeSlot) };
        const entity realm = zox_new();
        for (byte i = 0; i < zox_tst_sc_pieces; i++) {
            zox_tst_sc_items[i] = spawn_realm_item2(world, prefab_item, "fixture clothes");
            zox_setv(zox_tst_sc_items[i], SlotType, types[i]);
            zox_add_id(zox_tst_sc_items[i], kinds[i]);
            zox_set_parent(world, zox_tst_sc_items[i], realm);
        }
        const entity character = zox_new();
        zox_set_link(world, character, RealmLink, realm);
        const entity body = zox_new();
        zox_add(body, Body);
        zox_set_parent(world, body, character);
        for (byte i = 0; i < zox_tst_sc_worn; i++) {
            const entity slot = zox_tst_sc_slots[i] = zox_new();
            zox_add(slot, Slot);
            zox_add(slot, EquipSlot);
            zox_add_id(slot, tags[i]);
            zox_setv(slot, SlotType, types[i]);
            zox_set_parent(world, slot, body);
        }
        zox_tst_sc_inventory = spawn_slots(world, character, 4);
        zox_add(zox_tst_sc_inventory, Inventory);
        zox_add(character, PlayerCharacter);
        zox_setv(character, BodyDirty, 0);
        zox_setv(character, GenerateCharacter, zox_dirty_end);
    }
    return zox_tst_sc_frames >= 5;
}

static void zox_tst_spare_clothes_check(ecs* world) {
    for (byte i = 0; i < zox_tst_sc_worn; i++) {
        const entity worn = zox_get_link(world, zox_tst_sc_slots[i], DataLink);
        zox_tst_check(zox_valid(worn) && zox_get_prefab(world, worn) == zox_tst_sc_items[i], "piece [%i] isn't worn", i);
    }
    int held[zox_tst_sc_pieces] = { 0 };
    iter it = zox_children(world, zox_tst_sc_inventory);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity item = zox_has(it.entities[j], Slot) ? zox_get_link(world, it.entities[j], DataLink) : 0;
            for (byte i = 0; i < zox_tst_sc_pieces && zox_valid(item); i++) {
                held[i] += zox_get_prefab(world, item) == zox_tst_sc_items[i];
            }
        }
    }
    for (byte i = 0; i < zox_tst_sc_pieces; i++) {
        const int expected = i >= zox_tst_sc_worn;
        zox_tst_check(held[i] == expected, "the inventory holds [%i] of piece [%i], not [%i]", held[i], i, expected);
    }
}

void zox_tsts_spare_clothes(ecs* world) {
    (void) world;
    zox_tst_add("spare_clothes", zox_tst_spare_clothes_ready, zox_tst_spare_clothes_check, 10);
    zox_tst_set_setup("spare_clothes", NULL, 1);
}
