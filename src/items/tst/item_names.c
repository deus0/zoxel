#ifndef zox_module_universe
// tst: item_names, every item the player holds is named as its realm item, not its entity's name with its id
//  - the starting inventory, then every realm item (the All Items cheat): each slot's item has a ZoxName, its
//    realm item's, as its icon's tooltip shows it (items/ui/eve/icon.c)
//  - was: a held cokie's tooltip read "cokie_<id>" until it was picked up and put down
//  - run: bash bsh/tst.sh item_names
byte zox_tst_in_stage = 0;
int zox_tst_in_items = 0, zox_tst_in_unnamed = 0;

static void zox_tst_item_names_read(ecs* world, entity inventory) {
    iter it = zox_children(world, inventory);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            const entity item = zox_has(it.entities[j], Slot) ? zox_get_link(world, it.entities[j], DataLink) : 0;
            if (!zox_valid(item)) {
                continue;
            }
            zox_tst_in_items++;
            const char* name = zox_has(item, ZoxName) ? zox_getv(item, ZoxName) : NULL;
            const entity prefab = zox_get_prefab(world, item);
            const char* realm_name = zox_valid(prefab) && zox_has(prefab, ZoxName) ? zox_getv(prefab, ZoxName) : NULL;
            if (!name || !name[0] || (realm_name && strcmp(name, realm_name))) {
                zox_tst_in_unnamed++;
                zox_logw("[tst] item_names: [%s] is named [%s], its realm item [%s]", zox_getn(item),
                    name ? name : "(none)", realm_name ? realm_name : "(none)");
            }
        }
    }
}

byte zox_tst_item_names_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    const entity inventory = zox_get_child_by_id(world, character, zox_id(Inventory));
    if (!zox_valid(inventory)) {
        zox_tst_waiting = "the player's inventory";
        return 0;
    }
    if (zox_tst_in_stage == 0) {
        zox_tst_item_names_read(world, inventory);
        all_items_add_slots(world, character);
        give_character_all_items(world, character);
        zox_tst_in_stage = 1;
        return 0;
    }
    zox_tst_item_names_read(world, inventory);
    return 1;
}

void zox_tst_item_names_check(ecs* world) {
    (void) world;
    zox_log("[tst] item_names: [%i] items read, [%i] without their realm item's name", zox_tst_in_items, zox_tst_in_unnamed);
    zox_tst_check(zox_tst_in_items, "the player held no items");
    zox_tst_check(!zox_tst_in_unnamed, "[%i] items aren't named as their realm item", zox_tst_in_unnamed);
}
#endif
