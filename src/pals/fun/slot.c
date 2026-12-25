// A pal in its owner's action bar: the slot links the pal itself. That link isn't saved (SaveApart: a pal has its own
//  journal, loaded after its owner's character), the pal keeps which slot it was in (PalSlot)

entity pal_bar_slot(ecs* world, entity character, byte index) {
    const entity bar = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Actionbar)) : 0;
    if (!zox_valid(bar)) {
        return 0;
    }
    entity slots[layouts2_children_capacity];
    const uint count = zox_get_children_by_id(world, bar, slots, layouts2_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        if (zox_getv(slots[i], ChildIndex) == index) {
            return slots[i];
        }
    }
    return 0;
}

// its slot's number, from 1, 0 for none
byte pal_slot_of(ecs* world, entity character, entity pal) {
    entity slot;
    for (byte i = 0; (slot = pal_bar_slot(world, character, i)); i++) {
        if (zox_get_link(world, slot, DataLink) == pal) {
            return i + 1;
        }
    }
    return 0;
}

static byte pal_on_mouse(ecs* world, entity pal) {
    byte held = 0;
    zox_each_linked(world, DataLink, pal, holder) {
        held |= zox_has(holder, DataMouse);
    }
    return held;
}

// one that's out, its icon taken off the bar and put down elsewhere, is called back in; on the mouse still, it's waited for
void pals_slots_return(ecs* world, entity owner) {
    const entity character = zox_get_link(world, owner, CharacterLink);
    if (!pal_bar_slot(world, character, 0)) {
        return;
    }
    entity_array_d* pals = pals_collect(world, owner);
    for (size_t i = 0; i < pals->size; i++) {
        const entity pal = pals->data[i];
        if (zox_has(pal, PalSummoned) && zox_has(pal, PalSlot) && zox_getv(pal, PalSlot) && !pal_on_mouse(world, pal) &&
            !pal_slot_of(world, character, pal))
        {
            pal_dismiss(world, pal);
        }
    }
    dispose_entity_array_d(pals);
}

// which slots an owner's pals are in, kept on them as they change (sys/journal.c) and before their character goes; one put
//  away is written then, its journal passed by while it's disabled
void pals_slots_keep(ecs* world, entity owner) {
    const entity character = zox_get_link(world, owner, CharacterLink);
    if (!pal_bar_slot(world, character, 0)) {
        return;     // no bar yet, or it's gone
    }
    entity_array_d* pals = pals_collect(world, owner);
    for (size_t i = 0; i < pals->size; i++) {
        const entity pal = pals->data[i];
        if (pal_on_mouse(world, pal)) {
            continue;       // where it was, till it's put down
        }
        const byte slot = pal_slot_of(world, character, pal);
        if (slot != (zox_has(pal, PalSlot) ? zox_getv(pal, PalSlot) : 0)) {
            zox_setv(pal, PalSlot, slot);
            zox_add(pal, PalStored);
        }
    }
    dispose_entity_array_d(pals);
}

// and back in them, loaded; a slot something else has since is left
void pals_slots_restore(ecs* world, entity owner) {
    const entity character = zox_get_link(world, owner, CharacterLink);
    entity_array_d* pals = pals_collect(world, owner);
    for (size_t i = 0; i < pals->size; i++) {
        const byte number = zox_has(pals->data[i], PalSlot) ? zox_getv(pals->data[i], PalSlot) : 0;
        const entity slot = number ? pal_bar_slot(world, character, number - 1) : 0;
        if (slot && !zox_valid(zox_get_link(world, slot, DataLink))) {
            zox_set_link(world, slot, DataLink, pals->data[i]);
            zox_add(slot, DataDirty);
        }
    }
    dispose_entity_array_d(pals);
}
