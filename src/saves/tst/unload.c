static void zox_tst_save_journal_unload_check(ecs* world) {
    const char* path = zox_tst_path("unload.zox");
    remove(path);
    const entity root = zox_new();
    zox_add(root, Saver);
    const ulong id = assign_entity_id(world, root);
    zox_setv(root, SaveTestInt, 1);
    zox_setv(root, SaveTestFloat, 1.0f);
    zox_setv(zox_id(SaveTestFloat), SaveLod, 1);
    zox_setv(root, SaveLod, 1);
    if (!save_journal_bind(world, root, path)) {
        zox_tst_check(0, "could not bind the unload fixture");
        zox_delete(root);
        zox_remove(zox_id(SaveTestFloat), SaveLod);
        return;
    }
    zox_tst_check(save_journal_shutdown(world), "shutdown did not flush an initial snapshot");
    zox_setv(root, SaveLod, 0);
    zox_setv(root, SaveTestInt, 2);
    zox_setv(root, SaveTestFloat, 3.0f);
    FILE* owned = zox_getv(root, FileLink);
    zox_getm(root, FileLink)->value = NULL;
    zox_tst_check(!save_journal_unload(world, root) && zox_alive(root) &&
        zox_has(root, SaveDirty), "a failed flush destroyed the dirty Saver");
    if (zox_alive(root)) {
        zox_getm(root, FileLink)->value = owned;
        zox_tst_check(save_journal_unload(world, root) && !zox_alive(root),
            "successful unload did not destroy the Saver");
    } else {
        fclose(owned);
    }
    FILE* file = fopen(path, "rb");
    const entity restored = file ? save_tree_read(world, file) : 0;
    zox_tst_check(restored && resolve_entity_id(world, id) == restored &&
        zox_getv(restored, SaveTestInt) == 2 && zox_getv(restored, SaveTestFloat) == 3.0f,
        "unload lost a dirty value or deferred detail");
    if (restored) zox_delete(restored);
    if (file) fclose(file);
    zox_remove(zox_id(SaveTestFloat), SaveLod);
    remove(path);
}
