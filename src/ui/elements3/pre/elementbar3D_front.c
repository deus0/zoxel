/*entity spawn_prefab_elementbar3D_front(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("elementbar3D_front");
    zox_add(e, NodeGraphLinker);
    zox_link(world, e, NodeGraphLink, texture_graph_fill);
    zox_set(e, Generate, { zox_dirty_trigger });
    zox_set(e, FillColor, { front_bar3D_color });
    zox_set(e, LayoutSize, { int2_one });
    zox_set(e, TextureSize, { int2_one });
    prefab_set_mesh3D_vertices(world, e, square_vertices, 4, statbar_front_mesh_scale);
    return e;
}*/
