static void zox_tst_save_tree_delta_check(ecs* world) {
    FILE* file = tmpfile();
    zox_tst_check(file != NULL, "could not open a delta journal");
    if (!file) return;
    const entity root = zox_new();
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "save_delta_fixture");
    zox_setv(prefab, SaveTestDouble, 2.0);
    const entity child = zox_ins(world, prefab);
    const entity removed = zox_new();
    zox_add(root, Saver);
    zox_set_parent(world, child, root);
    zox_set_parent(world, removed, child);
    const ulong root_id = assign_entity_id(world, root);
    const ulong child_id = assign_entity_id(world, child);
    const ulong removed_id = assign_entity_id(world, removed);
    zox_setv(root, SaveLod, 2);
    zox_setv(zox_id(SaveTestFloat), SaveLod, 2);
    zox_setv(child, SaveTestFloat, 1.25f);
    zox_setv(child, SaveTestInt, 11);
    zox_setv(child, SaveTestUint, 5);
    zox_setv(child, SaveTestByte, 9);
    zox_setv(child, SaveTestDouble, 8.0);
    zox_link(world, child, SaveTestTreeLink, root);
    zox_tst_check(save_tree_write(world, root, file), "could not write the initial tree");
    const long snapshot = ftell(file);

    zox_setv(root, SaveLod, 0);
    zox_setv(child, SaveTestFloat, 5.0f);
    const entity distant[] = { zox_id(SaveTestFloat) };
    zox_tst_check(save_tree_append_fields(world, file, child, NULL, 0) &&
        save_tree_append_fields(world, file, child, distant, 1) && ftell(file) == snapshot,
        "an empty change set or an excluded LOD wrote a frame");
    const entity added = zox_new();
    zox_set_parent(world, added, child);
    const ulong added_id = assign_entity_id(world, added);
    zox_add(added, SaveTestTag);
    zox_tst_check(save_tree_append_branch(world, file, added), "could not append a branch addition");

    zox_setv(child, SaveTestInt, 22);
    zox_setv(child, SaveTestByte, 10); // Not in the change set.
    zox_setv(child, SaveTestDouble, 2.0);
    zox_remove(child, SaveTestUint);
    zox_unlink(world, child, SaveTestTreeLink, root);
    zox_link(world, child, SaveTestTreeLink, added);
    const entity changed[] = {
        zox_id(SaveTestInt), zox_id(SaveTestUint), zox_id(SaveTestDouble), zox_id(SaveTestTreeLink)
    };
    zox_tst_check(save_tree_append_fields(world, file, child, changed, sizeof(changed) / sizeof(changed[0])),
        "could not append selected changed definitions");
    zox_delete(removed);
    zox_tst_check(save_tree_append_removal(file, removed_id), "could not append an entity removal");
    const long completed = ftell(file);
    zox_tst_check(completed > snapshot && fwrite("ZO", 1, 2, file) == 2,
        "could not simulate a torn final frame");

    zox_delete(root);
    zox_setv(prefab, SaveTestDouble, 4.0);
    rewind(file);
    const entity loaded = save_tree_read(world, file);
    const entity restored = resolve_entity_id(world, child_id);
    const entity added_again = resolve_entity_id(world, added_id);
    zox_tst_check(loaded && resolve_entity_id(world, root_id) == loaded &&
        restored && added_again && !resolve_entity_id(world, removed_id),
        "addition or removal was lost during replay");
    if (loaded && restored && added_again) {
        zox_tst_check(zox_getv(restored, SaveTestInt) == 22 && !zox_has(restored, SaveTestUint),
            "a changed value or removed component was lost during replay");
        zox_tst_check(zox_getv(restored, SaveTestByte) == 9 && zox_getv(restored, SaveTestFloat) == 1.25f,
            "an unselected definition or excluded LOD overwrote committed data");
        zox_tst_check(zox_getv(restored, SaveTestDouble) == 4.0,
            "reset did not restore the current prefab default");
        zox_tst_check(zox_get_link(world, restored, SaveTestTreeLink) == added_again &&
            !zox_get_link_index(world, restored, SaveTestTreeLink, 1) &&
            zox_get_parent(world, added_again) == restored && zox_has(added_again, SaveTestTag),
            "link replacement or branch contents were lost");
    }
    if (loaded) zox_delete(loaded);

    // A complete but malformed patch is an error even after a valid prefix.
    const byte malformed[] = { 0, 0, 0, 0, 0, 0, 0, 0, save_tree_patch_remove };
    zox_tst_check(save_journal_resume(file) && ftell(file) == completed &&
        save_frame_write(file, malformed, sizeof(malformed)), "could not append malformed patch fixture");
    rewind(file);
    zox_tst_check(!save_tree_read(world, file) && !resolve_entity_id(world, root_id) &&
        !resolve_entity_id(world, added_id), "a malformed patch left a partially restored tree");
    zox_remove(zox_id(SaveTestFloat), SaveLod);
    zox_delete(prefab);
    fclose(file);
}
