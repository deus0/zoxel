// tst: quantity_zero_swing, the last held item survives its current swing, then goes; an unused zero stack goes at once
static byte zox_tst_quantity_zero_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_quantity_zero_check(ecs* world) {
    const entity user = zox_new();
    const entity skeleton = zox_new();
    zox_add(skeleton, Skeleton);
    zox_link(world, user, SkeletonLink, skeleton);
    const entity item = zox_new();
    zox_add(item, Item);
    zox_setv(item, Quantity, 0);
    zox_set_parent_non_fragment(world, item, user);
    zox_add(item, QuantityDirty);
    zox_setv(skeleton, SwingAction, item);
    zox_setv(skeleton, SwingStart, 100.0);
    zox_setv(skeleton, SwingSpeed, 0.25f);
    zox_setv(skeleton, SwingKind, zox_swing_place);

    zox_tst_animation_run_at(world, zox_id(quantity_zero_system), 100.05);
    zox_tst_check(zox_valid(item), "the last item was deleted during its place swing");
    zox_tst_animation_run_at(world, zox_id(quantity_zero_system), 100.26);
    zox_tst_check(!zox_valid(item), "the zero item outlived its completed swing");

    const entity unused = zox_new();
    zox_add(unused, Item);
    zox_setv(unused, Quantity, 0);
    zox_add(unused, QuantityDirty);
    zox_tst_animation_run_at(world, zox_id(quantity_zero_system), 100.26);
    zox_tst_check(!zox_valid(unused), "an unused zero item was not deleted");
    zox_delete(user);
    zox_delete(skeleton);
}
