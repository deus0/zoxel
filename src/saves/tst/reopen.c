static void zox_tst_save_journal_history(ecs* world) {
    const char* path = zox_tst_path("history.zox");
    const int rounds = 256;
    remove(path);
    entity root = zox_new();
    zox_add(root, Saver);
    const ulong id = assign_entity_id(world, root);
    zox_setv(root, SaveTestInt, 0);
    byte ok = save_journal_bind(world, root, path);
    for (int cycle = 0; ok && cycle < 3; cycle++) {
        save_journal_state* state = zox_getv(root, SaveJournal);
        FILE* file = zox_getv(root, FileLink);
        ok = save_journal_flush(world, root, file, state);
        double early = 0, late = 0, worst = 0, short_scan = 0, long_scan = 0;
        for (int i = 0; ok && i < rounds; i++) {
            zox_setv(root, SaveTestInt, cycle * rounds + i + 1);
            const long before = state->committed;
            const double start = get_time_ms();
            ok = save_journal_flush(world, root, file, state) && state->committed > before;
            const double elapsed = get_time_ms() - start;
            if (i < 32) early += elapsed;
            if (i >= rounds - 32) late += elapsed;
            if (elapsed > worst) worst = elapsed;
            if (i == 31 || i == rounds - 1) {
                const long committed = state->committed;
                const double scan_start = get_time_ms();
                for (int sample = 0; ok && sample < 32; sample++) {
                    zox_modified(root, SaveTestInt);
                    ok = save_journal_flush(world, root, file, state) && state->committed == committed;
                }
                const double mean = (get_time_ms() - scan_start) / 32;
                if (i == 31) short_scan = mean;
                else long_scan = mean;
            }
        }
        const long length = state->committed;
        zox_delete(root);
        root = 0;
        if (!ok) break;
        const double start = get_time_ms();
        ok = save_tree_compact(world, path);
        const double compact = get_time_ms() - start;
        root = ok ? save_journal_load(world, path) : 0;
        ok = root && resolve_entity_id(world, id) == root && zox_has(root, SaveTestInt) &&
            zox_getv(root, SaveTestInt) == (cycle + 1) * rounds &&
            zox_getv(root, SaveJournal)->committed < length;
        zox_log("[metric] save history cycle=%d updates=%d bytes=%ld first_mean_ms=%.3f last_mean_ms=%.3f max_flush_ms=%.3f compact_ms=%.3f",
            cycle + 1, rounds, length, early / 32, late / 32, worst, compact);
        zox_log("[metric] unchanged flush scan mean_ms at 32=%0.3f at %d=%0.3f", short_scan, rounds, long_scan);
    }
    zox_tst_check(ok, "repeated small updates did not survive replay and compaction");
    if (root) zox_delete(root);
    remove(path);
}

static void zox_tst_save_edit_loaded(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity root = it->entities[i];
        if (!zox_has(root, Loading)) zox_setv(root, SaveTestInt, 19);
    }
}

static void zox_tst_save_journal_reopen_check(ecs* world) {
    zox_tst_save_journal_history(world);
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
