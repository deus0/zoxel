entity spawn_prefab_popup3(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("popup3");
    zox_add(e, NodeGraphLinker);
    zox_link(world, e, NodeGraphLink, texture_graph_fill);
    zox_set(e, Generate, { zox_dirty_trigger });
    zox_set(e, LayoutSize, { int2_one });
    zox_set(e, TextureSize, { int2_one });
    zox_set(e, DestroyInTime, { 0 });
    return e;
}
