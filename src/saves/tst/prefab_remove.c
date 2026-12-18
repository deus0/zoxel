zox_tag(SaveTestPrefabLink);

static void zox_tst_save_prefab_removals_register(ecs* world) {
    zoxd_tag(SaveTestPrefabLink);
    zox_add(zox_id(SaveTestPrefabLink), Saved);
    zox_add(zox_id(SaveTestPrefabLink), SavedLink);
}

static void zox_tst_save_prefab_removals_check(ecs* world) {
    const char* path = zox_tst_path("removed-prefab.zox");
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "removed_prefab_fixture");
    const entity removed = zox_new();
    const entity kept = zox_new();
    assign_entity_id(world, removed);
    assign_entity_id(world, kept);
    zox_setv(prefab, SaveTestInt, 42);
    zox_add(prefab, SaveTestTag);
    zox_link(world, prefab, SaveTestPrefabLink, removed);
    zox_link(world, prefab, SaveTestPrefabLink, kept);
    const entity source = zox_ins(world, prefab);
    zox_add(source, Saver);
    assign_entity_id(world, source);
    zox_tst_check(zox_has(source, SaveTestInt) && zox_has(source, SaveTestTag) &&
        zox_is_linked(world, source, SaveTestPrefabLink, removed) &&
        zox_is_linked(world, source, SaveTestPrefabLink, kept), "prefab removal fixture has no copied defaults");
    zox_remove(source, SaveTestInt);
    zox_remove(source, SaveTestTag);
    zox_unlink(world, source, SaveTestPrefabLink, removed);
    zox_tst_check(!zox_is_linked(world, source, SaveTestPrefabLink, removed) &&
        zox_is_linked(world, source, SaveTestPrefabLink, kept), "fixture could not remove a copied relationship");
    FILE* file = fopen(path, "wb");
    const byte written = file && save_tree_write(world, source, file);
    if (file) fclose(file);
    zox_delete(source);
    zox_tst_check(written, "could not write the prefab removal snapshot");
    for (int cycle = 0; cycle < 2 && written; cycle++) {
        if (cycle) zox_tst_check(save_tree_compact(world, path), "could not compact the prefab removal snapshot");
        file = fopen(path, "rb");
        const entity root = file ? save_tree_read(world, file) : 0;
        if (file) fclose(file);
        zox_tst_check(root && !zox_has(root, SaveTestInt) && !zox_has(root, SaveTestTag),
            "removed prefab value or tag was resurrected");
        zox_tst_check(root && !zox_is_linked(world, root, SaveTestPrefabLink, removed) &&
            zox_is_linked(world, root, SaveTestPrefabLink, kept),
            "prefab relationship removal was lost, removed=%u kept=%u",
            root ? zox_is_linked(world, root, SaveTestPrefabLink, removed) : 0,
            root ? zox_is_linked(world, root, SaveTestPrefabLink, kept) : 0);
        if (root) zox_delete(root);
    }
    const entity managed = save_journal_load(world, path);
    zox_tst_check(managed != 0, "could not reopen the managed prefab fixture");
    if (managed) {
        save_journal_state* state = zox_getv(managed, SaveJournal);
        const long committed = state->committed;
        zox_unlink(world, managed, SaveTestPrefabLink, kept);
        zox_link(world, managed, SaveTestPrefabLink, kept);
        zox_tst_check(state->count &&
            save_journal_flush(world, managed, zox_getv(managed, FileLink), state) &&
            state->committed == committed, "an unchanged copied relationship appended another frame");
        zox_delete(managed);
    }
    zox_delete(prefab);
    zox_delete(removed);
    zox_delete(kept);
    remove(path);
}
