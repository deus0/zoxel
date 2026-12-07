// tst: npc_spawn_locks, only asynchronous cloned or combined bodies wait on child-vox bounds
//  - run: bash bsh/tst.sh npc_spawn_locks --module npcs
static byte zox_tst_npc_spawn_locks_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_npc_spawn_locks_check(ecs* world) {
    const entity npc = zox_new();
    zox_tst_check(npc_spawn_movement_locks(world, npc) == movement_lock_chunk,
        "an instanced model waits for a child-vox bounds event it never sends");
    zox_add(npc, CharacterUnique);
    zox_tst_check(npc_spawn_movement_locks(world, npc) == (movement_lock_chunk | movement_lock_bounds),
        "a cloned body doesn't wait for its bounds");
    zox_remove(npc, CharacterUnique);
    zox_add(npc, SkeletonOwner);
    zox_tst_check(npc_spawn_movement_locks(world, npc) == (movement_lock_chunk | movement_lock_bounds),
        "a combined skeleton body doesn't wait for its bounds");
    zox_delete(npc);
}
