byte zox_tst_held_block = 0;
byte zox_tst_held_cube = 0;
byte zox_tst_held_drink = 0;    // a potion (ItemDrink), not a cookie
byte zox_tst_held_sword = 0;    // a sword (Sword), not a cookie

static inline entity zox_tst_held_cookie(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            byte is_block = zox_has(it.entities[i], Item) && zox_valid(zox_get_link(world, it.entities[i], BlockLink));
            if (is_block && zox_tst_held_cube && item_vox_extent(world, it.entities[i]).x > 0) {
                is_block = 0;
            }
            const byte food = zox_has(it.entities[i], ItemVox) && zox_has(it.entities[i], ItemConsumable) &&
                zox_has(it.entities[i], ItemDrink) == zox_tst_held_drink;
            const byte sword = zox_has(it.entities[i], Sword);
            if (zox_tst_held_sword ? sword : zox_tst_held_block ? is_block : food) {
                found = it.entities[i];
            }
        }
    }
    return found;
}
