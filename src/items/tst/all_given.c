// tst: all_items, the All Items cheat gives every realm item, a slot each (all.c)
//  - bare: a realm of 40 items (every 4th stackable, as spawn_realm_item2 makes them), a character in it with a 16
//    slot inventory (spawn_slots, as a player character's) holding one of them already
//  - all_items_add_slots, then give_character_all_items: every realm item is in a slot, its last among them
//  - was: 64 slots, fewer than the realm's items, the last (oil) never given
//  - run: bash bsh/tst.sh all_items
// tst: item_names, every item a character holds is named as its realm item, not its entity's name with its id
//  - all_items' fixture: the one it held (add_item_to_slot_manager, as picked up or a reward) and every one given
//  - was: a held cookie's tooltip read "cookie_<id>" until it was picked up and put down
//  - run: bash bsh/tst.sh item_names
#define zox_tst_ag_count 40
static entity zox_tst_ag_items[zox_tst_ag_count], zox_tst_ag_inventory;
static int zox_tst_ag_given[zox_tst_ag_count];
static int zox_tst_ag_read, zox_tst_ag_unnamed;

static byte zox_tst_all_given_ready(ecs* world) {
    static entity character;
    if (character) {
        return 1;
    }
    const entity realm = zox_new();
    for (int i = 0; i < zox_tst_ag_count; i++) {
        char name[32];
        snprintf(name, sizeof(name), "fixture item %i", i);
        zox_tst_ag_items[i] = spawn_realm_item2(world, i % 4 ? prefab_item : prefab_item_stackable, name);
        zox_set_parent(world, zox_tst_ag_items[i], realm);
    }
    character = zox_new();
    zox_set_link(world, character, RealmLink, realm);
    zox_tst_ag_inventory = spawn_slots(world, character, 16);
    zox_add(zox_tst_ag_inventory, Inventory);
    add_item_to_slot_manager(world, zox_tst_ag_inventory, character, zox_tst_ag_items[1], 1);
    all_items_add_slots(world, character);
    give_character_all_items(world, character);
    return 0;
}

// what's in the inventory: each realm item's slots, and how many aren't named as their realm item
static void zox_tst_all_given_read(ecs* world) {
    iter it = zox_children(world, zox_tst_ag_inventory);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity item = zox_has(it.entities[j], Slot) ? zox_get_link(world, it.entities[j], DataLink) : 0;
            if (!zox_valid(item)) {
                continue;
            }
            zox_tst_ag_read++;
            const entity prefab = zox_get_prefab(world, item);
            for (int i = 0; i < zox_tst_ag_count; i++) {
                zox_tst_ag_given[i] += prefab == zox_tst_ag_items[i];
            }
            const char* name = zox_has(item, ZoxName) ? zox_getv(item, ZoxName) : NULL;
            const char* realm_name = zox_valid(prefab) && zox_has(prefab, ZoxName) ? zox_getv(prefab, ZoxName) : NULL;
            if (!name || !name[0] || !realm_name || strcmp(name, realm_name)) {
                zox_tst_ag_unnamed++;
                zox_logw("[tst] item_names: [%s] is named [%s], its realm item [%s]", zox_getn(item), name ? name : "(none)",
                    realm_name ? realm_name : "(none)");
            }
        }
    }
}

static void zox_tst_all_items_check(ecs* world) {
    zox_tst_all_given_read(world);
    int given = 0;
    for (int i = 0; i < zox_tst_ag_count; i++) {
        given += zox_tst_ag_given[i] > 0;
    }
    zox_log("[tst] [metric] all_items: realm items [%i], given [%i], in slots [%i]", zox_tst_ag_count, given, zox_tst_ag_read);
    zox_tst_check(given == zox_tst_ag_count, "[%i] of [%i] realm items given", given, zox_tst_ag_count);
    zox_tst_check(zox_tst_ag_given[zox_tst_ag_count - 1], "the realm's last item wasn't given");
    zox_tst_check(zox_tst_ag_given[1] == 2, "the item it held is in [%i] slots, not its own and the one given",
        zox_tst_ag_given[1]);
}

static void zox_tst_item_names_given_check(ecs* world) {
    zox_tst_all_given_read(world);
    zox_log("[tst] item_names: [%i] items read, [%i] without their realm item's name", zox_tst_ag_read, zox_tst_ag_unnamed);
    zox_tst_check(zox_tst_ag_read > zox_tst_ag_count, "the character holds [%i] items, not its one and the [%i] given",
        zox_tst_ag_read, zox_tst_ag_count);
    zox_tst_check(!zox_tst_ag_unnamed, "[%i] items aren't named as their realm item", zox_tst_ag_unnamed);
}

void zox_tsts_all_given(ecs* world) {
    (void) world;
    zox_tst_add("all_items", zox_tst_all_given_ready, zox_tst_all_items_check, 10);
    zox_tst_set_setup("all_items", NULL, 1);
    zox_tst_add("item_names", zox_tst_all_given_ready, zox_tst_item_names_given_check, 10);
    zox_tst_set_setup("item_names", NULL, 1);
}
