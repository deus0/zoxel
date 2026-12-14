entity spawn_prefab_process(ecs *world) {
    zox_prefab();
    zox_prefab_name("process");
    zox_add(e, NodeRun);
    zox_add(e, PreInitialize);
    // a pending start, not PreInitialize's: spawned after the update phase (from a click), PreInitialize was gone by
    //  the next update, the process never started (the editor's previews, tst editor_playtest)
    zox_setv(e, NodeStart, 1);
    return e;
}
