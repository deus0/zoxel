// gear's stats (its realm item's stat children) on its wearer (the item's holder) while it's in an equip slot
static inline void equip_slot_stats(ecs* world, entity slot, float sign) {
    const entity item = zox_get_link(world, slot, DataLink);
    if (zox_valid(item)) {
        add_source_stats(world, zox_get_parent(world, item), zox_get_prefab(world, item), sign);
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
