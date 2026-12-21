entity spawn_chunk2_parent(ecs* world, entity owner) {
    zox_instance(prefab_chunk2_parent);
    zox_set_unique_name(e, "chunk2_parent");
    zox_set_parent(world, e, owner);
    return e;
}

// During deferred setup the caller supplies each coordinate once.
// Set the initial tree on the entity so the same path works before and after a merge.
entity spawn_chunk2(ecs* world, entity parent, int2 position, const byte* tiles) {
    if (!zox_valid(parent) || !chunk2_position_valid(position) || find_chunk2(world, parent, position)) {
        return 0;
    }
    zox_instance(prefab_chunk2);
    zox_set_unique_name(e, "chunk2");
    zox_set_parent(world, e, parent);
    TileNode root;
    create_TileNode(&root);
    if (tiles) {
        from_array_TileNode(&root, chunk2_depth, tiles);
    }
    zox_set_ptr(e, TileNode, root);
    collapse_TileNode(&root);
    zox_setv(e, Chunk2Position, position);
    return e;
}
