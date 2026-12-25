static inline entity data_ui_slot(ecs* world, entity e) {
    if (!zox_valid(e)) {
        return 0;
    }
    return zox_has(e, Slot) ? e : zox_get_link(world, e, SlotLink);
}

static inline byte data_ui_pickup_disabled(ecs* world, entity e) {
    const entity slot = data_ui_slot(world, e);
    return zox_has(e, PickupDisabled) || (zox_valid(slot) && zox_has(slot, PickupDisabled));
}

byte data_ui_can_pickup(ecs* world, entity from) {
    return zox_valid(from) && zox_valid(zox_get_link(world, from, DataLink)) && !data_ui_pickup_disabled(world, from);
}

byte data_ui_can_transfer(ecs* world, entity from, entity to) {
    if (!zox_valid(from) || !zox_valid(to)) {
        return 0;
    }
    const entity data = zox_get_link(world, from, DataLink);
    const entity target_data = zox_get_link(world, to, DataLink);
    if (!zox_valid(data) && !zox_valid(target_data)) {
        return 0;
    }
    if ((zox_valid(data) && data_ui_pickup_disabled(world, from)) ||
        (zox_valid(target_data) && data_ui_pickup_disabled(world, to)))
    {
        return 0;
    }
    const entity target_slot = data_ui_slot(world, to);
    if (zox_valid(target_slot) && !can_place_in_slot(world, target_slot, data)) {
        return 0;
    }
    if (!zox_valid(target_data)) {
        return 1;
    }
    const entity source_slot = data_ui_slot(world, from);
    return !zox_valid(source_slot) || can_place_in_slot(world, source_slot, target_data);
}

void data_ui_set(ecs* world, entity e, entity data) {
    zox_set_link(world, e, DataLink, data);
    clear_hold_effect(world, e);
    if (zox_has(e, DataMouse)) {
        zox_set_tag(e, Invisible, !zox_valid(data));
    }
    zox_add(e, DataDirty);
    const entity slot = data_ui_slot(world, e);
    if (zox_valid(slot) && slot != e) {
        zox_set_link(world, slot, DataLink, data);
        zox_add(slot, DataDirty);
    }
}

// the mouse is about to pick up what's in from: where it goes back to if it's never put down
//  - swapped for what was held, it goes to where that came from, empty still, if it can go in there
void data_ui_hold_from(ecs* world, entity mouse, entity from) {
    const entity slot = data_ui_slot(world, from);
    const byte shown = !zox_valid(slot);
    if (!shown && zox_valid(zox_get_link(world, mouse, DataLink)) && can_place_in_slot(world, zox_get_link(world, mouse, DataHeldFrom), zox_get_link(world, from, DataLink)))
    {
        return;
    }
    zox_set_tag(mouse, DataHeldShown, shown);
    zox_set_link(world, mouse, DataHeldFrom, shown ? 0 : slot);
}

static byte data_ui_return_to(ecs* world, entity mouse, entity slot, entity data) {
    const entity there = zox_get_link(world, slot, DataLink);
    if (!can_place_in_slot(world, slot, data)) {
        return 0;
    }
    if (!zox_valid(there)) {
        data_ui_set(world, mouse, 0);
        data_ui_set(world, slot, data);
        return 1;
    }
    // the rest of its stack
    const DataStack* stack = zox_has(there, DataStack) ? zox_get(there, DataStack) : NULL;
    if (!stack || !stack->value || !stack->value(world, there, data)) {
        return 0;
    }
    data_ui_set(world, mouse, 0);
    zox_add(slot, DataDirty);
    return 1;
}

// what's held goes back to where it was picked up, or by now something's there, to a free slot beside it; no room at all,
//  it's held still. Whether there's nothing held after
byte data_ui_return_held(ecs* world, entity mouse) {
    const entity data = zox_valid(mouse) ? zox_get_link(world, mouse, DataLink) : 0;
    if (!zox_valid(data)) {
        return 1;
    }
    if (zox_has(mouse, DataHeldShown)) {
        data_ui_set(world, mouse, 0);
        return 1;
    }
    const entity slot = zox_get_link(world, mouse, DataHeldFrom);
    if (!zox_valid(slot)) {
        return 0;
    }
    byte back = data_ui_return_to(world, mouse, slot, data);
    const entity holder = back ? 0 : zox_get_parent(world, slot);
    if (zox_valid(holder)) {
        entity_array_d* slots = zox_children_collect(world, holder, zox_id(Slot));
        for (size_t i = 0; i < slots->size && !back; i++) {
            back = !zox_valid(zox_get_link(world, slots->data[i], DataLink)) && data_ui_return_to(world, mouse, slots->data[i], data);
        }
        dispose_entity_array_d(slots);
    }
    return back;
}

byte data_ui_transfer(ecs* world, entity from, entity to) {
    if (!data_ui_can_transfer(world, from, to)) {
        return 0;
    }
    const entity data = zox_get_link(world, from, DataLink);
    const entity target_data = zox_get_link(world, to, DataLink);
    if (zox_has(from, DataMouse) && zox_valid(target_data)) {
        data_ui_hold_from(world, from, to);
    } else if (zox_has(to, DataMouse) && zox_valid(data)) {
        data_ui_hold_from(world, to, from);
    }
    data_ui_set(world, from, target_data);
    data_ui_set(world, to, data);
    return 1;
}

byte data_ui_click_transfer(ecs* world, entity from, entity to) {
    if (!zox_valid(from) || !zox_valid(to)) {
        return 0;
    }
    const entity data = zox_get_link(world, from, DataLink);
    const entity target_data = zox_get_link(world, to, DataLink);
    if (zox_valid(data) && zox_valid(target_data) && zox_has(target_data, DataStack)) {
        if (data_ui_pickup_disabled(world, from)) {
            return 0;
        }
        const entity target_slot = data_ui_slot(world, to);
        if (zox_valid(target_slot) && !can_place_in_slot(world, target_slot, data)) {
            return 0;
        }
        const DataStack* stack = zox_get(target_data, DataStack);
        if (stack->value && stack->value(world, target_data, data)) {
            data_ui_set(world, from, 0);
            zox_add(to, DataDirty);
            return 1;
        }
    }
    return data_ui_transfer(world, from, to);
}

