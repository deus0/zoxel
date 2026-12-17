static void zox_tst_save_edit_loaded(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity root = it->entities[i];
        if (!zox_has(root, Loading)) zox_setv(root, SaveTestInt, 19);
    }
}

static void zox_tst_save_journal_reopen_check(ecs* world) {
    const char* path = zox_tst_path("reopen.zox");
    remove(path);
    const entity original = zox_new();
    zox_add(original, Saver);
    const ulong id = assign_entity_id(world, original);
    zox_setv(original, SaveTestInt, 7);
    const byte bound = save_journal_bind(world, original, path);
    zox_tst_check(bound, "could not create a managed journal");
    if (!bound) {
        zox_delete(original);
        return;
    }

    save_journal_state* state = zox_getv(original, SaveJournal);
    FILE* owned = zox_getv(original, FileLink);
    zox_tst_check(save_journal_flush(world, original, owned, state),
        "could not commit the fixture snapshot");
    const long committed = state->committed;
    FILE* second = save_journal_open_managed(path, 0);
    zox_tst_check(!second, "another owner acquired the same live file");
    if (second) fclose(second);
    zox_delete(original);

    FILE* torn = fopen(path, "ab");
    const byte disturbed = torn && fwrite("ZO", 1, 2, torn) == 2;
    if (torn) fclose(torn);
    zox_tst_check(disturbed, "could not append a torn header");

    zox_on_add(zox_tst_save_edit_loaded, [none] saves.Loaded, [none] saves.SaveJournal);
    const entity loaded = save_journal_load(world, path);
    zox_tst_check(loaded && loaded != original && resolve_entity_id(world, id) == loaded &&
        zox_has(loaded, Loaded) && !zox_has(loaded, Loading) && zox_has(loaded, SaveDirty),
        "reopen did not publish a loaded, writable tree");
    if (loaded) {
        owned = zox_getv(loaded, FileLink);
        state = zox_getv(loaded, SaveJournal);
        zox_tst_check(state->committed == committed && ftell(owned) == committed,
            "reopen did not recover the last committed offset");
        zox_tst_check(save_journal_flush(world, loaded, owned, state) && state->committed > committed,
            "a change made by a Loaded observer was not saved on the reopened file");
        zox_delete(loaded);
    }
    FILE* readback = fopen(path, "rb");
    const entity restored = readback ? save_tree_read(world, readback) : 0;
    zox_tst_check(restored && resolve_entity_id(world, id) == restored &&
        zox_has(restored, SaveTestInt) && zox_getv(restored, SaveTestInt) == 19,
        "a reopened journal did not replay its new commit");
    if (restored) zox_delete(restored);
    if (readback) fclose(readback);
    remove(path);
}
