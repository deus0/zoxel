// tst: bounds_unlock, a body waiting on its model's bounds moves once they're known, though they came out the same
//  - run: bash bsh/tst.sh bounds_unlock
static byte zox_tst_bounds_unlock_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_bounds_unlock_check(ecs* world) {
    const entity e = zox_new();
    const float3 bounds = { 0.25f, 0.5f, 0.25f };
    zox_setv(e, Bounds3D, bounds);
    movement_lock(world, e, movement_lock_chunk | movement_lock_bounds);
    movement_unlock(world, e, movement_lock_chunk);
    const byte changed = grow_bounds3(world, e, zox_getm(e, Bounds3D), bounds);
    zox_tst_check(!changed && !zox_has(e, DisableMovement) && !zox_has(e, MovementLocks),
        "unchanged model bounds left the npc's spawn lock held");
    zox_delete(e);
}

static void zox_tsts_bounds_unlock(void) {
    zox_tst_add("bounds_unlock", zox_tst_bounds_unlock_ready, zox_tst_bounds_unlock_check, 30);
    zox_tst_set_setup("bounds_unlock", NULL, 1);
}
