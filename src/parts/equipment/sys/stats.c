// gear's stats (its realm item's stat children) on its wearer (the item's holder) while it's in an equip slot
//  - and its Equipped tag, so its journal knows it's worn
static inline void equip_slot_stats(ecs* world, entity slot, float sign) {
    const entity item = zox_get_link(world, slot, DataLink);
    if (zox_valid(item)) {
        add_source_stats(world, zox_get_parent(world, item), zox_get_prefab(world, item), sign);
        if (sign > 0) {
            zox_add(item, Equipped);
        } else if (zox_has(item, Equipped)) {
            zox_remove(item, Equipped);
        }
    }
}

void equip_stats_added(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        equip_slot_stats(world, e, 1);
    }
}

void equip_stats_removed(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        equip_slot_stats(world, e, -1);
    }
}
