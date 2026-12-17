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
