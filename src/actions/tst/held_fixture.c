byte zox_tst_held_block = 0;
byte zox_tst_held_cube = 0;

static inline entity zox_tst_held_cookie(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            byte is_block = zox_has(it.entities[i], Item) && zox_valid(zox_get_link(world, it.entities[i], BlockLink));
            if (is_block && zox_tst_held_cube && item_vox_extent(world, it.entities[i]).x > 0) {
                is_block = 0;
            }
            if (zox_tst_held_block ? is_block : (zox_has(it.entities[i], ItemVox) && zox_has(it.entities[i], ItemConsumable))) {
                found = it.entities[i];
            }
        }
    }
    return found;
}
