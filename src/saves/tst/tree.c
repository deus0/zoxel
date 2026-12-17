zox_tag(SaveTestTreeLink);

static void zox_tst_save_tree_check(ecs* world) {
    FILE* file = tmpfile();
    zox_tst_check(file != NULL, "could not open a temporary tree journal");
    if (!file) return;
    const entity root = zox_new();
    const entity prefab = zox_new();
    zox_make_prefab(prefab);
    zox_set_name(prefab, "save_tree_fixture");
    zox_setv(prefab, SaveTestInt, 3);
    zox_setv(prefab, SaveTestFloat, 1.5f);
    const entity child = zox_ins(world, prefab);
    const entity leaf = zox_new();
    const entity transient = zox_new();
    const entity nested = zox_new();
    zox_add(root, Saver);
    zox_add(nested, Saver);
    zox_set_parent(world, child, root);
    zox_set_parent(world, leaf, child);
    zox_set_parent(world, transient, child);
    zox_set_parent(world, nested, root);
    zox_setv(child, SaveTestInt, 17);
    zox_setv(child, SaveTestFloat, 1.5f);
    zox_setv(child, SaveTestUntagged, 91);
    zox_setv(leaf, SaveTestDouble, 2.5);
    zox_setv(zox_id(SaveTestDouble), SaveLod, 1);
    zox_add(leaf, SaveTestTag);
    zox_link(world, root, SaveTestTreeLink, leaf);
    zox_link(world, leaf, SaveTestTreeLink, child);
    const ulong root_id = assign_entity_id(world, root);
    const ulong child_id = assign_entity_id(world, child);
    const ulong leaf_id = assign_entity_id(world, leaf);
    const ulong nested_id = assign_entity_id(world, nested);
    zox_tst_check(save_tree_write(world, root, file), "tree snapshot could not be written");
    rewind(file);
    zox_tst_check(!save_tree_read(world, file) && resolve_entity_id(world, root_id) == root,
        "loading over a live identity changed its owner");
    zox_delete(root);

    // Changing the prefab default demonstrates that the equal override wasn't saved.
    zox_setv(prefab, SaveTestFloat, 7.5f);
    for (int cycle = 0; cycle < 3; cycle++) {
        rewind(file);
        const entity loaded = save_tree_read(world, file);
        const entity restored_child = resolve_entity_id(world, child_id);
        const entity restored_leaf = resolve_entity_id(world, leaf_id);
        zox_tst_check(loaded && loaded != root && resolve_entity_id(world, root_id) == loaded &&
            restored_child && restored_leaf, "persistent identities were not restored");
        if (!loaded || !restored_child || !restored_leaf) break;
        zox_tst_check(zox_has(loaded, Saver) && zox_get_parent(world, restored_child) == loaded &&
            zox_get_parent(world, restored_leaf) == restored_child, "the tree hierarchy changed");
        zox_tst_check(zox_getp(world, restored_child) == prefab &&
            zox_has(restored_child, SaveTestInt) && zox_getv(restored_child, SaveTestInt) == 17 &&
            zox_has(restored_child, SaveTestFloat) && zox_getv(restored_child, SaveTestFloat) == 7.5f,
            "prefab defaults or differences did not survive");
        zox_tst_check(!zox_has(restored_child, SaveTestUntagged) &&
            !zox_has(restored_leaf, SaveTestDouble) && zox_has(restored_leaf, SaveTestTag) &&
            !resolve_entity_id(world, nested_id) && zox_get_children_count(world, restored_child) == 1,
            "tree eligibility was not applied");
        zox_tst_check(zox_get_link(world, loaded, SaveTestTreeLink) == restored_leaf &&
            zox_get_link(world, restored_leaf, SaveTestTreeLink) == restored_child,
            "forward and backward persistent links did not resolve");
        zox_delete(loaded);
        zox_tst_check(!resolve_entity_id(world, child_id) && !resolve_entity_id(world, leaf_id),
            "deleting the loaded root leaked entities");
    }

    // The frame checksum can be valid while the tree payload itself is malformed.
    rewind(file);
    byte* payload;
    size_t size;
    if (save_frame_read(file, &payload, &size) == save_frame_ready) {
        FILE* malformed = tmpfile();
        zox_tst_check(malformed != NULL, "could not open a malformed tree fixture");
        if (malformed) {
            const byte wrote = save_frame_write(malformed, payload, size - 1);
            rewind(malformed);
            zox_tst_check(wrote && !save_tree_read(world, malformed) &&
                !resolve_entity_id(world, root_id) && !resolve_entity_id(world, child_id) &&
                !resolve_entity_id(world, leaf_id), "malformed tree left partially loaded entities");
            fclose(malformed);
        }
        free(payload);
    } else {
        zox_tst_check(0, "could not read the tree frame for malformed payload testing");
    }
    zox_remove(zox_id(SaveTestDouble), SaveLod);
    zox_delete(prefab);
    fclose(file);
}

static void zox_tst_save_tree_missing_link_check(ecs* world) {
    FILE* file = tmpfile();
    zox_tst_check(file != NULL, "could not open a temporary link journal");
    if (!file) return;
    const entity root = zox_new();
    const entity target = zox_new();
    zox_add(root, Saver);
    const ulong id = assign_entity_id(world, root);
    assign_entity_id(world, target);
    zox_link(world, root, SaveTestTreeLink, target);
    const byte wrote = save_tree_write(world, root, file);
    zox_delete(root);
    zox_delete(target);
    rewind(file);
    zox_tst_check(wrote && !save_tree_read(world, file) && !resolve_entity_id(world, id),
        "a missing external link left a partially restored root");
    fclose(file);
}

static void zox_tst_save_tree_register(ecs* world) {
    zoxd_nf_links(SaveTestTreeLink);
    zox_add(zox_id(SaveTestTreeLink), Saved);
    zox_add(zox_id(SaveTestTreeLink), SavedLink);
}
