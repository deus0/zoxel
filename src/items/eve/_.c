#include "place.c"

// an item's count changed in place (its QuantityDirty): its journal hears of it (saves)
void item_quantity_saved_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_modified(it->entities[i], Quantity);
    }
}

void zox_events_items(ecs* world) {
    zox_on_add(item_quantity_saved_event, [none] items.Quantity, [none] items.QuantityDirty);
    zox_observer(on_place_hit, EcsOnSet, [in] bones.SwingMark, [none] bones.Skeleton);
}