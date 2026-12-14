// tst: item_names_case, names lowercase in data, found in any case, shown capitalised (names/fun/names.c)
//  - a realm item "bronze coin": found as "Bronze Coin", "BRONZE COIN" and "bronze_coin" (a command's), not "bronze"
//  - its icon's tooltip (item_icon_tooltip_text) reads "[Bronze Coin] x3"
static byte zox_tst_item_names_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_item_names_check(ecs* world) {
    const entity realm = zox_new();
    const entity coin = spawn_realm_item2(world, prefab_item_stackable, "bronze coin");
    zox_set_parent(world, coin, realm);
    const char* asked[] = { "bronze coin", "Bronze Coin", "BRONZE COIN", "bronze_coin" };
    for (uint i = 0; i < sizeof(asked) / sizeof(*asked); i++) {
        zox_tst_check(child_named(world, realm, zox_id(Item), asked[i]) == coin, "[%s] didn't find the bronze coin", asked[i]);
    }
    zox_tst_check(!child_named(world, realm, zox_id(Item), "bronze"), "a part of its name found it");
    const entity item = zox_ins(world, coin);
    zox_setv(item, Quantity, 3);
    const entity slot = zox_new();
    zox_set_link(world, slot, DataLink, item);
    const entity icon = zox_new();
    zox_set_link(world, icon, SlotLink, slot);
    char text[64];
    item_icon_tooltip_text(world, icon, text, sizeof(text));
    zox_tst_check(!strcmp(text, "[Bronze Coin] x3\n"), "its tooltip read [%s]", text);
    zox_delete(icon);
    zox_delete(slot);
    zox_delete(item);
    zox_delete(realm);
}

void zox_tsts_item_names_case(ecs* world) {
    (void) world;
    zox_tst_add("item_names_case", zox_tst_item_names_ready, zox_tst_item_names_check, 10);
    zox_tst_set_setup("item_names_case", NULL, 1);
}
