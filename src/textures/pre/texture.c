// texture graphs (ins/graph.c), a kind each
entity texture_graph_fill;      // fill
entity texture_graph_frame;     // cut corners: an outline, lighter at its corners, a fill with a gradient, a bevel, a rule
entity texture_graph_icon;      // a circle's outline and fill
entity texture_graph_arrow;     // an arrow's fill and outline
entity texture_graph_plus;      // a plus's fill and outline
entity texture_graph_water;     // animated ripples
entity texture_graph_noise;     // a block's plain texture: its fill varied (dirt)
entity texture_graph_graybox;   // a block's texture in graybox mode (texture_mode): grey, its edge black

// e drawn by graph on core Generate (a prefab's instances inherit it)
void set_texture_graph(ecs* world, entity e, entity graph) {
    zox_add(e, NodeGraphLinker);
    zox_link(world, e, NodeGraphLink, graph);
    zox_setv(e, Generate, zox_dirty_trigger);
}

entity spawn_prefab_texture(ecs *world, int2 size) {
    zox_prefab();
    zox_prefab_name("texture");
    zox_add(e, Texture);
    zox_set(e, TextureData, { 0 });
    zox_set(e, TextureSize, { size });
    return e;
}

entity spawn_texture(ecs *world, entity prefab, int2 size) {
    zox_instance(prefab);
    zox_set(e, TextureSize, { size });
    return e;
}
