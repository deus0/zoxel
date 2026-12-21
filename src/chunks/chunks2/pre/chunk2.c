static entity spawn_prefab_chunk2(ecs* world) {
    zox_prefab();
    zox_prefab_name("chunk2");
    zox_add(e, Chunk2);
    zox_setv(e, NodeDepth, chunk2_depth);
    zox_add(e, TileNode);
    return e;
}

static entity spawn_prefab_chunk2_parent(ecs* world) {
    zox_prefab();
    zox_prefab_name("chunk2_parent");
    zox_add(e, Chunk2Parent);
    return e;
}
