// gear and body parts, what goes in a typed slot, are one a slot
byte item_stacks(ecs* world, entity item) {
    return zox_has(item, Quantity) && !zox_has(item, SlotType);
}

byte can_stack_items(ecs* world, entity a, entity b) {
    if (!zox_valid(a) || !zox_valid(b)) {
        return 0;
    }
    if (!item_stacks(world, a) || !item_stacks(world, b)) {
        return 0;
    }
    return zox_getv(a, Quantity) + zox_getv(b, Quantity) <= max_stack_quantity;
}

byte stack_items(ecs* world, entity a, entity b) {
    if (!zox_valid(a) || !zox_valid(b)) {
        return 0;
    }
    if (!zox_has(a, Quantity) || !zox_has(b, Quantity)) {
        return 0;
    }
    const byte quantity = zox_getv(a, Quantity) + zox_getv(b, Quantity);
    Quantity* a_quantity = zox_getm(a, Quantity);
    a_quantity->value = quantity;
    Quantity* b_quantity = zox_getm(b, Quantity);
    b_quantity->value = 0;
    zox_add(a, QuantityDirty);
    zox_add(b, QuantityDirty);
    return 1;
}

byte stack_data_items(ecs* world, entity target, entity source) {
    if (zox_get_prefab(world, target) != zox_get_prefab(world, source) || !can_stack_items(world, target, source)) {
        return 0;
    }
    return stack_items(world, target, source);
}
