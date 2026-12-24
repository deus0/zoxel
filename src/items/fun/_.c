#include "label.c"
#include "linked.c"
#include "slot_manager.c"

// an item's stack size, 1 if it doesn't stack, 0 if invalid
byte get_item_quantity(ecs* world, entity item) {
    if (!zox_valid(item)) {
        return 0;
    }
    return zox_has(item, Quantity) ? zox_getv(item, Quantity) : 1;
}

// a new item like item (same prefab and user), holding quantity of its own
static inline entity spawn_item_like(ecs* world, entity item, byte quantity) {
    const entity prefab = zox_get_prefab(world, item);
    if (!zox_valid(prefab)) {
        return 0;
    }
    const entity e = spawn_user_item(world, zox_get_parent(world, item), prefab);
    zox_setv(e, Quantity, quantity);
    return e;
}

// splits half of a stack (rounded down) off into a new item, returns it, 0 if it can't split
entity split_item_stack(ecs* world, entity item) {
    if (!zox_valid(item) || !zox_has(item, Quantity)) {
        return 0;
    }
    Quantity* quantity = zox_getm(item, Quantity);
    if (quantity->value < 2) {
        return 0;
    }
    const byte half = quantity->value / 2;
    const entity e = spawn_item_like(world, item, half);
    if (!e) {
        return 0;
    }
    quantity->value -= half;
    zox_add(item, QuantityDirty);
    return e;
}

// takes one off a stack into a new item, returns it (the stack deletes itself at 0)
entity take_one_item(ecs* world, entity item) {
    if (!zox_valid(item) || !zox_has(item, Quantity)) {
        return 0;
    }
    Quantity* quantity = zox_getm(item, Quantity);
    if (!quantity->value) {
        return 0;
    }
    const entity e = spawn_item_like(world, item, 1);
    if (!e) {
        return 0;
    }
    quantity->value--;
    zox_add(item, QuantityDirty);
    return e;
}

// moves one item from a stack onto another stack of the same item, returns 0 if it can't
byte add_one_item(ecs* world, entity to, entity from) {
    if (!zox_valid(to) || !zox_valid(from) ||
        !item_stacks(world, to) || !item_stacks(world, from) ||
        zox_get_prefab(world, to) != zox_get_prefab(world, from))
    {
        return 0;
    }
    Quantity* to_quantity = zox_getm(to, Quantity);
    Quantity* from_quantity = zox_getm(from, Quantity);
    if (!from_quantity->value || to_quantity->value >= max_stack_quantity) {
        return 0;
    }
    to_quantity->value++;
    from_quantity->value--;
    zox_add(to, QuantityDirty);
    zox_add(from, QuantityDirty);
    return 1;
}
#include "multi_block.c"

// how many of a realm item (its prefab) a user holds, all its stacks
uint count_user_items(ecs* world, entity user, entity item) {
    uint count = 0;
    iter it = zox_children(world, user);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Item) && zox_get_prefab(world, e) == item) {
                count += get_item_quantity(world, e);
            }
        }
    }
    return count;
}

// takes count of a realm item off a user's stacks (an emptied stack deletes itself, quantity_zero_system)
void take_user_items(ecs* world, entity user, entity item, uint count) {
    iter it = zox_children(world, user);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, Item) || !zox_has(e, Quantity) || zox_get_prefab(world, e) != item) {
                continue;
            }
            Quantity* quantity = zox_getm(e, Quantity);
            const byte taken = quantity->value < count ? quantity->value : count;
            quantity->value -= taken;
            count -= taken;
            zox_add(e, QuantityDirty);
        }
    }
}
