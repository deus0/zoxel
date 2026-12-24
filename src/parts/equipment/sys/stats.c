// gear's stats (its realm item's stat children) on its wearer (the item's holder) while it's in an equip slot
//  - and its Equipped tag, so its journal knows it's worn; TakenOff once it isn't any more
static void equip_slot_stats(ecs* world, entity item, float sign) {
    if (zox_valid(item)) {
        add_source_stats(world, zox_get_parent(world, item), zox_get_prefab(world, item), sign);
        if (sign > 0) {
            zox_add(item, Equipped);
            zox_remove(item, TakenOff);
        } else if (zox_has(item, Equipped)) {
            zox_remove(item, Equipped);
            zox_add(item, TakenOff);
        }
    }
}

void equip_stats_added(iter* it) {
    zox_sys_world();
    equip_slot_stats(world, zox_pair_second(world, it->event_id), 1);
}

void equip_stats_removed(iter* it) {
    zox_sys_world();
    equip_slot_stats(world, zox_pair_second(world, it->event_id), -1);
}
