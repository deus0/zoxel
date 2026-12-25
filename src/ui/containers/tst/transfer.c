// tst: data_transfer, generic UI moves and swaps arbitrary data without giving every slot item semantics
typedef struct {
    entity slot;
    entity icon;
    entity data;
} zox_tst_data_ui;

static zox_tst_data_ui zox_tst_data_ui_new(ecs* world) {
    zox_tst_data_ui fixture = { .slot = zox_new(), .icon = zox_new(), .data = zox_new() };
    zox_set_link(world, fixture.icon, SlotLink, fixture.slot);
    zox_set_link(world, fixture.slot, DataLink, fixture.data);
    zox_set_link(world, fixture.icon, DataLink, fixture.data);
    return fixture;
}

static void zox_tst_data_ui_link(ecs* world, zox_tst_data_ui* fixture, entity data) {
    fixture->data = data;
    zox_set_link(world, fixture->slot, DataLink, data);
    zox_set_link(world, fixture->icon, DataLink, data);
}

static byte zox_tst_data_stack(ecs* world, entity target, entity source) {
    (void) source;
    zox_setv(target, SlotType, 23);
    return 1;
}

static byte zox_tst_data_transfer_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_data_transfer_check(ecs* world) {
    zox_tst_data_ui source = zox_tst_data_ui_new(world);
    zox_tst_data_ui target = zox_tst_data_ui_new(world);
    const entity first = source.data;
    zox_set_link(world, target.slot, DataLink, 0);
    zox_set_link(world, target.icon, DataLink, 0);
    zox_tst_check(data_ui_transfer(world, source.icon, target.icon), "an ordinary data move was rejected");
    zox_tst_check(!zox_get_link(world, source.slot, DataLink) && zox_get_link(world, target.slot, DataLink) == first,
        "the move didn't update the slots");
    zox_tst_check(zox_has(source.icon, DataDirty) && zox_has(target.slot, DataDirty),
        "the move didn't mark both sides dirty");

    // holding data, its tooltip is its data module's (items: "[Cookie] x3"), not its entity's name ("cookie_<id>")
    zox_set_name(first, "Test data");
    data_icon_tooltip_update(world, source.icon, first);
    zox_tst_check(!zox_getv(source.icon, TooltipEvent) && !zox_getv(source.icon, TooltipText)[0],
        "a data icon writes its data's tooltip [%s] (its data's module does)", zox_getv(source.icon, TooltipText));
    data_icon_tooltip_update(world, source.icon, 0);
    zox_tst_check(!zox_getv(source.icon, TooltipText)[0], "an emptied data icon kept its old tooltip");

    const entity second = zox_new();
    zox_tst_data_ui_link(world, &source, second);
    zox_tst_check(data_ui_transfer(world, source.icon, target.icon), "an ordinary data swap was rejected");
    zox_tst_check(zox_get_link(world, source.slot, DataLink) == first && zox_get_link(world, target.slot, DataLink) == second,
        "the arbitrary entities didn't swap");

    zox_add(source.slot, PickupDisabled);
    zox_tst_check(!data_ui_can_pickup(world, source.icon), "a fixed source allowed pickup");
    zox_tst_check(!data_ui_transfer(world, source.icon, target.icon), "a fixed source moved its data");
    zox_remove(source.slot, PickupDisabled);
    zox_add(target.slot, PickupDisabled);
    zox_tst_check(!data_ui_transfer(world, source.icon, target.icon), "a swap displaced a fixed target");
    zox_remove(target.slot, PickupDisabled);

    zox_setv(target.slot, SlotType, 7);
    zox_tst_check(!data_ui_transfer(world, source.icon, target.icon), "a typed target accepted untyped data");
    zox_setv(target.slot, SlotType, 0);

    zox_setv(source.slot, SlotType, 9);
    zox_setv(source.data, SlotType, 9);
    zox_setv(target.slot, SlotType, 9);
    zox_setv(target.data, SlotType, 10);
    zox_tst_check(!data_ui_transfer(world, source.icon, target.icon), "a swap ignored the source slot's incoming type");

    const entity mouse = zox_new();
    const entity arbitrary = zox_new();
    const entity unslotted = zox_new();
    zox_set_link(world, mouse, DataLink, arbitrary);
    zox_tst_check(data_ui_transfer(world, mouse, unslotted), "an unslotted data holder rejected arbitrary data");
    zox_tst_check(zox_get_link(world, unslotted, DataLink) == arbitrary && !zox_get_link(world, mouse, DataLink),
        "the unslotted move moved the wrong data");
    zox_tst_check(data_ui_transfer(world, mouse, unslotted), "an empty data mouse couldn't pick up from the other side");
    zox_tst_check(zox_get_link(world, mouse, DataLink) == arbitrary && !zox_get_link(world, unslotted, DataLink),
        "the reverse pickup moved the wrong data");

    zox_tst_data_ui stacking = zox_tst_data_ui_new(world);
    zox_tst_data_ui dragged = zox_tst_data_ui_new(world);
    zox_setv(stacking.data, DataStack, zox_tst_data_stack);
    zox_tst_check(data_ui_click_transfer(world, dragged.icon, stacking.icon), "the data's stack callback was rejected");
    zox_tst_check(!zox_get_link(world, dragged.slot, DataLink) && zox_get_link(world, stacking.slot, DataLink) == stacking.data,
        "stacking moved the target or kept the source");
    zox_tst_check(zox_getv(stacking.data, SlotType) == 23, "the data-owned stack callback didn't run");

    zox_set_link(world, unslotted, DataLink, arbitrary);
    zox_set_link(world, mouse, DataLink, 0);
    zox_add(unslotted, PickupDisabled);
    zox_tst_check(!data_ui_can_pickup(world, unslotted) && !data_ui_transfer(world, unslotted, mouse),
        "a direct-data icon without a slot allowed pickup");
}

// tst: data_held_return, what's held on the mouse goes back to where it was picked up
//  - swapped for another on the way, that goes where the first came from; its place taken since, to a free one beside it;
//    all full, it's held still; picked up from no slot, it's only put down
static void zox_tst_data_held_check(ecs* world) {
    const entity mouse = zox_new(), bag = zox_new(), first = zox_new(), second = zox_new(), third = zox_new();
    entity slots[2];
    for (int i = 0; i < 2; i++) {
        slots[i] = zox_new();
        zox_add(slots[i], Slot);
        zox_set_parent(world, slots[i], bag);
    }
    zox_add(mouse, DataMouse);
    zox_set_link(world, slots[0], DataLink, first);
    zox_set_link(world, slots[1], DataLink, second);
    zox_tst_check(data_ui_return_held(world, mouse), "nothing held, something still is");
    data_ui_transfer(world, mouse, slots[0]);
    zox_tst_check(zox_get_link(world, mouse, DataLink) == first, "the first isn't held");
    zox_tst_check(data_ui_return_held(world, mouse) && zox_get_link(world, slots[0], DataLink) == first &&
        !zox_get_link(world, mouse, DataLink), "the first didn't go back");
    data_ui_transfer(world, mouse, slots[0]);
    data_ui_transfer(world, mouse, slots[1]);
    zox_tst_check(zox_get_link(world, mouse, DataLink) == second, "the second isn't held");
    zox_tst_check(data_ui_return_held(world, mouse) && zox_get_link(world, slots[0], DataLink) == second &&
        zox_get_link(world, slots[1], DataLink) == first, "swapped, the second didn't go where the first was");
    data_ui_transfer(world, mouse, slots[0]);
    data_ui_set(world, slots[0], third);
    zox_tst_check(!data_ui_return_held(world, mouse) && zox_get_link(world, mouse, DataLink) == second, "all full, it's gone");
    data_ui_set(world, slots[1], 0);
    zox_tst_check(data_ui_return_held(world, mouse) && zox_get_link(world, slots[1], DataLink) == second,
        "its place taken, it didn't go to the free one");
    const entity shown = zox_new();
    zox_set_link(world, shown, DataLink, first);
    data_ui_transfer(world, mouse, shown);
    zox_tst_check(data_ui_return_held(world, mouse) && !zox_get_link(world, mouse, DataLink), "from no slot, it's held still");
}

void zox_tsts_ui_transfer() {
    zox_tst_add("data_held_return", zox_tst_data_transfer_ready, zox_tst_data_held_check, 10);
    zox_tst_add("data_transfer", zox_tst_data_transfer_ready, zox_tst_data_transfer_check, 10);
}
