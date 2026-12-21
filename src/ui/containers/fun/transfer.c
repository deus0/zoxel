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

static void data_ui_set(ecs* world, entity e, entity data) {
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

byte data_ui_transfer(ecs* world, entity from, entity to) {
    if (!data_ui_can_transfer(world, from, to)) {
        return 0;
    }
    const entity data = zox_get_link(world, from, DataLink);
    const entity target_data = zox_get_link(world, to, DataLink);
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

