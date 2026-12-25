// A player's pals' box: slots for those not in the action bar, as an inventory's for items, its own to arrange
//  - each keeps which slot it was in (PalPlace, saved in its journal), and goes back there: off the bar, out of the
//    viewer, loaded; something else in it by then, or newly caught, it's the first empty one's
//  - it grows by a row as it fills, there's room for one more always
//  - made and filled in the journals' system (sys/journal.c), immediate: a slot linked is seen at once
#define pal_box_row 4
#define pal_box_least 24
#define pal_slot_type 200           // a pal's and its slots' kind (SlotType, past slots/sta's): nothing else goes in them

entity pal_box(ecs* world, entity player) {
    return zox_valid(player) ? zox_get_child_by_id(world, player, zox_id(PalBox)) : 0;
}

// it's somewhere: in a slot (the box's, the bar's), on a mouse or in the viewer
static byte pal_placed(ecs* world, entity pal) {
    byte placed = 0;
    zox_each_linked(world, DataLink, pal, holder) {
        placed |= zox_has(holder, Slot) || zox_has(holder, DataMouse) || zox_has(holder, PalViewSlot);
    }
    return placed;
}

static void pal_box_add(ecs* world, entity box, byte count) {
    add_more_slots(world, box, count);
    entity_array_d* slots = zox_children_collect(world, box, zox_id(Slot));
    for (size_t i = 0; i < slots->size; i++) {
        zox_setv(slots->data[i], SlotType, pal_slot_type);
    }
    dispose_entity_array_d(slots);
}

static void pal_box_put(ecs* world, entity slot, entity pal) {
    zox_set_link(world, slot, DataLink, pal);
    zox_add(slot, DataDirty);
}

static entity pal_box_slot(ecs* world, entity box, uint index) {
    entity slot = 0;
    entity_array_d* slots = zox_children_collect(world, box, zox_id(Slot));
    for (size_t i = 0; i < slots->size && !slot; i++) {
        slot = zox_getv(slots->data[i], ChildIndex) == index ? slots->data[i] : 0;
    }
    dispose_entity_array_d(slots);
    return slot;
}

void pal_box_fill(ecs* world, entity player) {
    entity box = pal_box(world, player);
    if (!box) {
        box = spawn_slots(world, player, 0);
        zox_add(box, PalBox);
        pal_box_add(world, box, pal_box_least);
    }
    entity_array_d* pals = pals_collect(world, player);
    for (size_t i = 0; i < pals->size; i++) {
        zox_setv(pals->data[i], SlotType, pal_slot_type);
    }
    // those with a place of their own first, or one without took it
    for (byte own = 2; own--; ) {
        for (size_t i = 0; i < pals->size; i++) {
            const entity pal = pals->data[i];
            const uint place = zox_has(pal, PalPlace) ? zox_getv(pal, PalPlace) : 0;
            if ((own && !place) || pal_placed(world, pal)) {
                continue;
            }
            while (own && place > zox_get_children_count_by_id(world, box, zox_id(Slot)) && place <= layouts2_children_capacity) {
                pal_box_add(world, box, pal_box_row);
            }
            entity slot = own ? pal_box_slot(world, box, place - 1) : zox_get_empty_slot(world, box);
            if (own && (!slot || zox_valid(zox_get_link(world, slot, DataLink)))) {
                continue;       // taken: the next round's
            }
            if (!slot) {
                pal_box_add(world, box, pal_box_row);
                slot = zox_get_empty_slot(world, box);
            }
            if (slot) {
                pal_box_put(world, slot, pal);
            }
        }
    }
    // each keeps its place
    entity_array_d* slots = zox_children_collect(world, box, zox_id(Slot));
    byte room = 0;
    for (size_t i = 0; i < slots->size; i++) {
        const entity pal = zox_get_link(world, slots->data[i], DataLink);
        const uint place = zox_getv(slots->data[i], ChildIndex) + 1;
        room |= !zox_valid(pal);
        if (zox_valid(pal) && zox_has(pal, PalOrder) && (!zox_has(pal, PalPlace) || zox_getv(pal, PalPlace) != place)) {
            zox_setv(pal, PalPlace, place);
            zox_add(pal, PalStored);
        }
    }
    if (!room) {
        pal_box_add(world, box, pal_box_row);
    }
    dispose_entity_array_d(slots);
    dispose_entity_array_d(pals);
}
