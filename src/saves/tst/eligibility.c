static void zox_tst_save_eligibility_check(ecs* world) {
    const entity root = zox_new();
    const entity child = zox_new();
    const entity leaf = zox_new();
    const entity outside = zox_new();
    zox_add(root, Saver);
    zox_set_parent(world, child, root);
    zox_set_parent(world, leaf, child);
    zox_tst_check(!save_tree_owner(world, root), "Saver without an ID owned a tree");
    assign_entity_id(world, root);
    assign_entity_id(world, leaf);
    assign_entity_id(world, outside);
    zox_tst_check(save_tree_owner(world, root) == root &&
        !save_tree_owner(world, leaf) && !save_tree_owner(world, outside),
        "a branch without an identified parent or Saver was eligible");
    assign_entity_id(world, child);
    zox_tst_check(save_tree_owner(world, leaf) == root, "nested descendant lost its owning Saver");
    zox_add(child, Saver);
    zox_tst_check(save_tree_owner(world, leaf) == child, "nested Saver did not establish a separate boundary");

    const entity definition = zox_id(SaveTestInt);
    zox_tst_check(save_definition_at_lod(world, root, definition) &&
        !save_definition_at_lod(world, root, zox_id(SaveTestUntagged)),
        "default detail did not include only marked definitions");
    zox_setv(definition, SaveLod, 2);
    zox_setv(root, SaveLod, 1);
    zox_tst_check(!save_definition_at_lod(world, root, definition), "minimum SaveLod was ignored");
    zox_setv(root, SaveLod, 2);
    zox_tst_check(save_definition_at_lod(world, root, definition), "matching SaveLod excluded a definition");
    zox_remove(definition, SaveLod);
    zox_delete(outside);
    zox_delete(root);
}
