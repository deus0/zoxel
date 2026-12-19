static void zox_tst_save_journal_overflow(ecs* world) {
    const char* path = zox_tst_path("overflow.zox");
    const entity root = zox_new();
    zox_add(root, Saver);
    assign_entity_id(world, root);
    zox_setv(root, SaveTestInt, 8);
    remove(path);
    if (!save_journal_bind(world, root, path)) {
        zox_tst_check(0, "could not bind the allocation failure fixture");
        zox_delete(root);
        return;
    }
    save_journal_state* state = zox_getv(root, SaveJournal);
    FILE* file = zox_getv(root, FileLink);
    state->fail_field_growth = 1;
    zox_modified(root, SaveTestInt);
    zox_tst_check(state->overflow && !state->count &&
        save_journal_flush(world, root, file, state) &&
        state->committed > 0 && !state->overflow, "initial snapshot could not recover from a lost notification");
    const long committed = state->committed;
    state->fail_field_growth = 0;
    zox_setv(root, SaveTestInt, 9);
    state->capacity = state->count;
    state->fail_field_growth = 1;
    zox_setv(root, SaveTestFloat, 2.5f);
    zox_tst_check(!save_journal_unload(world, root) && zox_alive(root) &&
        state->committed == committed && state->count && zox_has(root, SaveDirty),
        "overflowed journal abandoned a dirty Saver or advanced its committed prefix");
    if (zox_alive(root)) zox_delete(root);
    file = fopen(path, "rb");
    const entity loaded = file ? save_tree_read(world, file) : 0;
    zox_tst_check(loaded && zox_has(loaded, SaveTestInt) && zox_getv(loaded, SaveTestInt) == 8,
        "notification loss corrupted the committed snapshot");
    if (loaded) zox_delete(loaded);
    if (file) fclose(file);
    remove(path);
}

static void zox_tst_save_journal_detail(ecs* world) {
    const char* path = zox_tst_path("detail.zox");
    const entity root = zox_new();
    const entity child = zox_new();
    zox_add(root, Saver);
    assign_entity_id(world, root);
    zox_set_parent(world, child, root);
    const ulong child_id = assign_entity_id(world, child);
    zox_setv(zox_id(SaveTestFloat), SaveLod, 2);
    zox_setv(child, SaveTestFloat, 2.5f);
    remove(path);
    if (save_journal_bind(world, root, path)) {
        save_journal_state* state = zox_getv(root, SaveJournal);
        FILE* file = zox_getv(root, FileLink);
        zox_tst_check(save_journal_flush(world, root, file, state), "could not commit low detail snapshot");
        const long low = state->committed;
        zox_setv(root, SaveLod, 2);
        zox_tst_check(save_journal_flush(world, root, file, state) && state->committed > low,
            "raising Save LOD did not write the existing child value");
        const long high = state->committed;
        zox_remove(root, SaveLod);
        zox_setv(child, SaveTestFloat, 3.5f);
        zox_tst_check(save_journal_flush(world, root, file, state) && state->committed == high,
            "lowering Save LOD overwrote committed detail");
    } else {
        zox_tst_check(0, "could not bind the Save LOD fixture");
    }
    zox_delete(root);
    FILE* file = fopen(path, "rb");
    const entity loaded = file ? save_tree_read(world, file) : 0;
    const entity restored = loaded ? resolve_entity_id(world, child_id) : 0;
    zox_tst_check(restored && zox_has(restored, SaveTestFloat) && zox_getv(restored, SaveTestFloat) == 2.5f,
        "Save LOD did not preserve the committed child value");
    if (loaded) zox_delete(loaded);
    if (file) fclose(file);
    zox_remove(zox_id(SaveTestFloat), SaveLod);
    remove(path);
}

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
        // a member waiting for its ID: the tree isn't complete, it isn't unloaded (that member would be lost)
        const entity waiting = zox_new();
        zox_set_parent(world, waiting, root);
        zox_add(waiting, SaveIdentify);
        zox_tst_check(!save_journal_unload(world, root) && zox_alive(root) && zox_alive(waiting),
            "a tree with a member waiting for its ID unloaded");
        if (zox_alive(waiting)) {
            zox_remove(waiting, SaveIdentify);
            zox_delete(waiting);
        }
        zox_tst_check(zox_alive(root) && save_journal_unload(world, root) && !zox_alive(root),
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
    zox_tst_save_journal_overflow(world);
    zox_tst_save_journal_detail(world);
}
