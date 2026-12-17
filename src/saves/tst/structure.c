static void zox_tst_save_journal_structure_check(ecs* world) {
    const char* path = zox_tst_path("structure.zox");
    remove(path);
    const entity root = zox_new();
    zox_add(root, Saver);
    assign_entity_id(world, root);
    zox_setv(root, SaveLod, 1);
    zox_setv(zox_id(SaveTestFloat), SaveLod, 1);
    const entity mover = zox_new();
    const entity leaf = zox_new();
    const entity removed = zox_new();
    zox_set_parent(world, mover, root);
    zox_set_parent(world, leaf, mover);
    zox_set_parent(world, removed, root);
    const ulong mover_id = assign_entity_id(world, mover);
    const ulong leaf_id = assign_entity_id(world, leaf);
    const ulong removed_id = assign_entity_id(world, removed);
    zox_setv(leaf, SaveTestFloat, 12.5f);
    const byte bound = save_journal_bind(world, root, path);
    zox_tst_check(bound, "could not bind structural fixture");
    if (!bound) {
        zox_delete(root);
        zox_remove(zox_id(SaveTestFloat), SaveLod);
        return;
    }
    FILE* file = zox_getv(root, FileLink);
    save_journal_state* state = zox_getv(root, SaveJournal);
    zox_tst_check(save_journal_flush(world, root, file, state), "could not commit structural fixture");
    zox_remove(root, SaveDirty);
    zox_setv(root, SaveLod, 0);

    const entity first = zox_new();
    const ulong first_id = assign_entity_id(world, first); // Identity before parenting.
    zox_set_parent(world, first, root);
    const entity second = zox_new();
    zox_set_parent(world, second, first);
    const ulong second_id = assign_entity_id(world, second);
    zox_link(world, first, SaveTestTreeLink, second);
    zox_link(world, second, SaveTestTreeLink, first);
    zox_link(world, root, SaveTestTreeLink, second);
    zox_set_parent(world, mover, second);
    zox_delete(removed);
    zox_tst_check(zox_has(root, SaveDirty) && state->branch_count &&
        save_journal_flush(world, root, file, state) && !state->branch_count,
        "structural observers did not commit their pending changes");
    zox_delete(root);
    zox_remove(zox_id(SaveTestFloat), SaveLod);

    file = fopen(path, "rb");
    const entity loaded = file ? save_tree_read(world, file) : 0;
    const entity restored_first = resolve_entity_id(world, first_id);
    const entity restored_second = resolve_entity_id(world, second_id);
    const entity restored_mover = resolve_entity_id(world, mover_id);
    const entity restored_leaf = resolve_entity_id(world, leaf_id);
    zox_tst_check(loaded && restored_first && restored_second && restored_mover && restored_leaf &&
        !resolve_entity_id(world, removed_id), "branches did not replay their additions and removal");
    if (loaded && restored_first && restored_second && restored_mover && restored_leaf) {
        zox_tst_check(zox_get_parent(world, restored_mover) == restored_second &&
            zox_get_parent(world, restored_leaf) == restored_mover &&
            zox_has(restored_leaf, SaveTestFloat) && zox_getv(restored_leaf, SaveTestFloat) == 12.5f,
            "moving a branch lost its committed detail or ancestry");
        zox_tst_check(zox_get_link(world, restored_first, SaveTestTreeLink) == restored_second &&
            zox_get_link(world, restored_second, SaveTestTreeLink) == restored_first &&
            zox_get_link(world, loaded, SaveTestTreeLink) == restored_second,
            "links to added branches did not resolve after structural replay");
    }
    if (loaded) zox_delete(loaded);
    if (file) fclose(file);
    remove(path);
}

static void zox_tst_save_journal_transfer_fixture(ecs* world, byte non_fragmenting) {
    const char* old_path = zox_tst_path(non_fragmenting ? "source-parent.zox" : "source-childof.zox");
    const char* new_path = zox_tst_path(non_fragmenting ? "destination-parent.zox" : "destination-childof.zox");
    remove(old_path);
    remove(new_path);
    const entity source = zox_new();
    const entity destination = zox_new();
    const entity branch = zox_new();
    const entity child = zox_new();
    zox_add(source, Saver);
    zox_add(destination, Saver);
    if (non_fragmenting) {
        zox_set_parent_non_fragment(world, branch, source);
        zox_set_parent_non_fragment(world, child, branch);
    } else {
        zox_set_parent(world, branch, source);
        zox_set_parent(world, child, branch);
    }
    assign_entity_id(world, source);
    assign_entity_id(world, destination);
    const ulong branch_id = assign_entity_id(world, branch);
    const ulong child_id = assign_entity_id(world, child);
    zox_setv(child, SaveTestInt, 42);
    const byte bound = save_journal_bind(world, source, old_path) &&
        save_journal_bind(world, destination, new_path);
    zox_tst_check(bound, "could not open transfer journals");
    if (bound) {
        zox_tst_check(save_journal_flush(world, source, zox_getv(source, FileLink), zox_getv(source, SaveJournal)) &&
            save_journal_flush(world, destination, zox_getv(destination, FileLink), zox_getv(destination, SaveJournal)),
            "could not write initial transfer snapshots");
        if (non_fragmenting) {
            zox_defer_begin();
            zox_set_parent_non_fragment(world, branch, destination);
            zox_defer_end();
        } else {
            zox_set_parent(world, branch, destination);
        }
        zox_tst_check(save_journal_flush(world, source, zox_getv(source, FileLink), zox_getv(source, SaveJournal)) &&
            save_journal_flush(world, destination, zox_getv(destination, FileLink), zox_getv(destination, SaveJournal)),
            "could not journal a branch transfer");
    }
    zox_delete(source);
    zox_delete(destination);
    FILE* source_file = fopen(old_path, "rb");
    FILE* target_file = fopen(new_path, "rb");
    const entity old_root = source_file ? save_tree_read(world, source_file) : 0;
    zox_tst_check(old_root && !resolve_entity_id(world, branch_id) && !resolve_entity_id(world, child_id),
        "the old journal kept ownership of the transferred branch");
    const entity new_root = target_file ? save_tree_read(world, target_file) : 0;
    const entity new_branch = resolve_entity_id(world, branch_id);
    const entity new_child = resolve_entity_id(world, child_id);
    zox_tst_check(new_root && new_branch && new_child &&
        zox_get_parent(world, new_branch) == new_root && zox_get_parent(world, new_child) == new_branch &&
        zox_has(new_child, SaveTestInt) && zox_getv(new_child, SaveTestInt) == 42,
        "the destination journal did not restore the transferred branch");
    if (old_root) zox_delete(old_root);
    if (new_root) zox_delete(new_root);
    if (source_file) fclose(source_file);
    if (target_file) fclose(target_file);
    remove(old_path);
    remove(new_path);
}

static void zox_tst_save_journal_transfer_check(ecs* world) {
    zox_tst_save_journal_transfer_fixture(world, 0);
    zox_tst_save_journal_transfer_fixture(world, 1);
}
