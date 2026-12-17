static void zox_tst_save_tree_compact_check(ecs* world) {
    const char* path = zox_tst_path("compact.zox");
    FILE* journal = fopen(path, "w+b");
    zox_tst_check(journal != NULL, "could not open a compaction fixture");
    if (!journal) return;
    const entity root = zox_new();
    zox_add(root, Saver);
    const ulong id = assign_entity_id(world, root);
    zox_setv(root, SaveLod, 2);
    zox_setv(zox_id(SaveTestFloat), SaveLod, 2);
    zox_setv(root, SaveTestFloat, 1.5f);
    zox_setv(root, SaveTestInt, 1);
    byte written = save_tree_write(world, root, journal);
    zox_setv(root, SaveLod, 0);
    const entity definition = zox_id(SaveTestInt);
    for (int i = 2; i <= 12 && written; i++) {
        zox_setv(root, SaveTestInt, i);
        written = save_tree_append_fields(world, journal, root, &definition, 1);
    }
    const long original = ftell(journal);
    written = written && fwrite("ZO", 1, 2, journal) == 2;
    fclose(journal);
    zox_tst_check(written, "could not prepare a journal with history and a torn tail");
    zox_tst_check(!save_tree_compact(world, path) && resolve_entity_id(world, id) == root,
        "compaction touched a live identity");
    zox_delete(root);

    zox_tst_check(written && save_tree_compact(world, path) && !resolve_entity_id(world, id),
        "compaction failed or left its temporary tree");
    journal = fopen(path, "r+b");
    zox_tst_check(journal != NULL, "compaction lost its source file");
    if (journal) {
        const byte shorter = !fseek(journal, 0, SEEK_END) && ftell(journal) < original;
        const long compacted = ftell(journal);
        rewind(journal);
        const entity restored = save_tree_read(world, journal);
        zox_tst_check(shorter && restored && resolve_entity_id(world, id) == restored &&
            zox_has(restored, SaveTestInt) && zox_getv(restored, SaveTestInt) == 12 &&
            zox_has(restored, SaveTestFloat) && zox_getv(restored, SaveTestFloat) == 1.5f,
            "compaction did not preserve the latest value and the previously saved detail");
        if (restored) zox_delete(restored);
        const byte corrupted = !fseek(journal, 0, SEEK_SET) && fputc('X', journal) != EOF;
        fclose(journal);
        const byte rejected = corrupted && !save_tree_compact(world, path);
        journal = fopen(path, "rb");
        zox_tst_check(rejected && journal && fgetc(journal) == 'X' && !fseek(journal, 0, SEEK_END) &&
            ftell(journal) == compacted && !resolve_entity_id(world, id),
            "failed compaction replaced its original journal");
        if (journal) fclose(journal);
    }
    zox_remove(zox_id(SaveTestFloat), SaveLod);
    remove(path);
}

static void zox_tst_save_journal_auto_compact_check(ecs* world) {
    const char* path = zox_tst_path("auto-compact.zox");
    remove(path);
    const entity root = zox_new();
    zox_add(root, Saver);
    const ulong id = assign_entity_id(world, root);
    zox_setv(root, SaveLod, 2);
    zox_setv(zox_id(SaveTestFloat), SaveLod, 2);
    zox_setv(root, SaveTestFloat, 1.5f);
    zox_setv(root, SaveTestInt, 1);
    const byte bound = save_journal_bind(world, root, path);
    zox_tst_check(bound, "could not bind the scheduled compaction fixture");
    if (!bound) {
        zox_delete(root);
        zox_remove(zox_id(SaveTestFloat), SaveLod);
        return;
    }
    FILE* file = zox_getv(root, FileLink);
    save_journal_state* state = zox_getv(root, SaveJournal);
    byte written = save_journal_flush(world, root, file, state);
    zox_setv(root, SaveLod, 0);
    for (int i = 2; i <= 12 && written; i++) {
        zox_setv(root, SaveTestInt, i);
        written = save_journal_flush(world, root, file, state);
    }
    const long expanded = state->committed;
    zox_tst_check(written, "could not fill the scheduled compaction fixture");
    zox_delete(root);

    const entity loaded = save_journal_load(world, path);
    zox_tst_check(loaded && resolve_entity_id(world, id) == loaded &&
        zox_has(loaded, SaveTestFloat) && zox_getv(loaded, SaveTestFloat) == 1.5f &&
        zox_has(loaded, SaveTestInt) && zox_getv(loaded, SaveTestInt) == 12,
        "scheduled compaction lost the persistent state");
    if (loaded) {
        state = zox_getv(loaded, SaveJournal);
        file = zox_getv(loaded, FileLink);
        zox_tst_check(state->committed > 0 && state->committed <= expanded / 2 &&
            ftell(file) == state->committed,
            "managed load did not compact a journal larger than twice its snapshot");
        FILE* other = save_journal_open_managed(path, 0);
        zox_tst_check(!other, "compaction failed to retain the replacement file's lock");
        if (other) fclose(other);
        zox_setv(loaded, SaveTestInt, 39);
        zox_tst_check(save_journal_flush(world, loaded, file, state),
            "could not write to the replacement journal");
        zox_delete(loaded);
    }
    file = fopen(path, "rb");
    const entity restored = file ? save_tree_read(world, file) : 0;
    zox_tst_check(restored && zox_has(restored, SaveTestInt) && zox_getv(restored, SaveTestInt) == 39,
        "a post-compaction write did not reach the file at its original path");
    if (restored) zox_delete(restored);
    if (file) fclose(file);
    zox_remove(zox_id(SaveTestFloat), SaveLod);
    remove(path);
}
