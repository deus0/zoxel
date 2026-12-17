enum { save_concurrent_count = 16 };
static entity save_concurrent_roots[save_concurrent_count];
static int save_concurrent_phase;

static const char* save_concurrent_path(int index) {
    char name[48];
    snprintf(name, sizeof(name), "root-%d.zox", index);
    return zox_tst_path(name);
}

static byte zox_tst_save_journal_concurrent_ready(ecs* world) {
    zox_tst_progress(save_concurrent_phase);
    if (!save_concurrent_phase) {
        for (int i = 0; i < save_concurrent_count; i++) {
            const entity root = zox_new();
            save_concurrent_roots[i] = root;
            zox_add(root, Saver);
            assign_entity_id(world, root);
            zox_setv(root, SaveTestInt, i);
            const char* path = save_concurrent_path(i);
            remove(path);
            zox_tst_check(save_journal_bind(world, root, path), "could not bind journal [%i]", i);
        }
        save_concurrent_phase++;
        return 0;
    }
    for (int i = 0; i < save_concurrent_count; i++) {
        if (zox_has(save_concurrent_roots[i], SaveDirty)) return 0;
    }
    if (save_concurrent_phase == 1) {
        for (int i = 0; i < save_concurrent_count; i++) {
            zox_setv(save_concurrent_roots[i], SaveTestInt, i + 100);
        }
        save_concurrent_phase++;
        return 0;
    }
    return 1;
}

static void zox_tst_save_journal_concurrent_check(ecs* world) {
    int first_worker = -1;
    byte parallel = 0;
    for (int i = 0; i < save_concurrent_count; i++) {
        const entity root = save_concurrent_roots[i];
        const SaveJournal* journal = zox_get(root, SaveJournal);
        if (journal && journal->value) {
            const int worker = journal->value->worker;
            if (first_worker < 0) first_worker = worker;
            parallel |= worker != first_worker;
        }
        const ulong id = zox_getv(root, ID);
        zox_delete(root);
        const char* path = save_concurrent_path(i);
        FILE* file = fopen(path, "rb");
        const entity loaded = file ? save_tree_read(world, file) : 0;
        zox_tst_check(loaded && resolve_entity_id(world, id) == loaded &&
            zox_has(loaded, SaveTestInt) && zox_getv(loaded, SaveTestInt) == i + 100,
            "journal [%i] did not replay its own data", i);
        if (loaded) zox_delete(loaded);
        if (file) fclose(file);
        remove(path);
    }
    const int workers = zox_stage_count(world);
    zox_tst_check(workers <= 1 || parallel, "only one worker wrote journals with [%i] stages configured", workers);
    zox_log("[metric] saved [%i] independent journals with [%i] stages (parallel: [%i])",
        save_concurrent_count, workers, parallel);
}
