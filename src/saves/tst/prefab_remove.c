zox_tag(SaveTestPrefabLink);

static void zox_tst_save_prefab_reconcile_check(ecs* world) {
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "reconcile_fixture");
    const entity child = zox_new();
    zox_make_prefab(child);
    zox_set_parent_non_fragment(world, child, prefab);
    zox_set_name(child, "socket");
    zox_setv(child, SaveTestInt, 12);
    zox_setv(child, SaveTestUint, 31);
    zox_link(world, child, SavePrefabSource, child);
    const entity retired = zox_new();
    zox_make_prefab(retired);
    zox_set_parent_non_fragment(world, retired, prefab);
    zox_set_name(retired, "retired_socket");
    zox_add(retired, SaveTestTag);
    zox_link(world, retired, SavePrefabSource, retired);

    const entity source = zox_ins(world, prefab);
    const entity socket = zox_get_child_by_id(world, source, zox_id(SaveTestInt));
    const entity retired_socket = zox_get_child_by_id(world, source, zox_id(SaveTestTag));
    FILE* file = tmpfile();
    zox_tst_check(file && socket && retired_socket && zox_get_children_count(world, source) == 2,
        "fixture did not instantiate both prefab sockets");
    zox_tst_check(socket && zox_get_link(world, socket, SavePrefabSource) == child,
        "non-fragmenting prefab instantiation did not preserve source provenance");
    if (file && socket && retired_socket) {
        zox_add(source, Saver);
        assign_entity_id(world, source);
        const ulong socket_id = assign_entity_id(world, socket);
        assign_entity_id(world, retired_socket);
        zox_delete(retired_socket);
        zox_setv(socket, SaveTestInt, 27);
        const byte written = save_tree_write(world, source, file);
        zox_delete(source);
        zox_setv(child, SaveTestUint, 50);
        rewind(file);
        const entity restored = written ? save_tree_read(world, file) : 0;
        const entity actual = resolve_entity_id(world, socket_id);
        const int children = restored ? zox_get_children_count(world, restored) : 0;
        zox_tst_check(restored && actual && zox_get_parent(world, actual) == restored &&
            zox_has(actual, SaveTestUint) && zox_getv(actual, SaveTestUint) == 50 &&
            zox_getv(actual, SaveTestInt) == 27 && children == 1 &&
            zox_get_child_by_id(world, restored, zox_id(SaveTestInt)) == actual,
            "restoring the prefab socket left %d children instead of reusing its instance", children);
        if (restored) zox_delete(restored);
    } else {
        zox_delete(source);
    }
    if (file) fclose(file);
    zox_delete(prefab);
}

static void zox_tst_save_prefab_removals_register(ecs* world) {
    zoxd_tag(SaveTestPrefabLink);
    zox_add(zox_id(SaveTestPrefabLink), Saved);
    zox_add(zox_id(SaveTestPrefabLink), SavedLink);
}

static void zox_tst_save_prefab_removals_check(ecs* world) {
    zox_tst_save_prefab_reconcile_check(world);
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
