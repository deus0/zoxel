// tst: movement_locks, independent owners hold and release DisableMovement without clearing one another
//  - direct chunk, bounds and sleep lock interleavings on one entity, no game or terrain; the model bounds' own: bones, bounds_unlock
//  - run: bash bsh/tst.sh movement_locks
static byte zox_tst_movement_locks_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_movement_locks_check(ecs* world) {
    const entity e = zox_new();
    movement_lock(world, e, movement_lock_chunk | movement_lock_bounds);
    movement_lock(world, e, movement_lock_sleep);
    zox_tst_check(zox_has(e, DisableMovement) && zox_getv(e, MovementLocks) ==
        (movement_lock_chunk | movement_lock_bounds | movement_lock_sleep), "the three owners didn't all lock movement");
    movement_unlock(world, e, movement_lock_chunk);
    zox_tst_check(zox_has(e, DisableMovement) && zox_getv(e, MovementLocks) == (movement_lock_bounds | movement_lock_sleep),
        "terrain gaining a chunk released the other owners");
    movement_unlock(world, e, movement_lock_bounds);
    zox_tst_check(zox_has(e, DisableMovement) && zox_getv(e, MovementLocks) == movement_lock_sleep,
        "bounds growing released sleep's lock");
    movement_lock(world, e, movement_lock_chunk);
    movement_unlock(world, e, movement_lock_sleep);
    zox_tst_check(zox_has(e, DisableMovement) && zox_getv(e, MovementLocks) == movement_lock_chunk,
        "waking released the remaining terrain lock");
    movement_unlock(world, e, movement_lock_chunk);
    zox_tst_check(!zox_has(e, DisableMovement) && !zox_has(e, MovementLocks), "the last owner left movement disabled");
    movement_unlock(world, e, movement_lock_chunk);
    zox_tst_check(!zox_has(e, DisableMovement) && !zox_has(e, MovementLocks), "repeated release underflowed the lock mask");
    zox_delete(e);
}
