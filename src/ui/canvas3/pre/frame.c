entity spawn_prefab_frame3(ecs *world, entity prefab) {
    entity e = zox_prefab_from_parent(world, prefab);
    zox_prefab_name("frame3");
    set_texture_graph(world, e, texture_graph_frame);
    zox_add(e, TextureMask);     // coloured as drawn (ui.frag): its colour changes draw nothing
    zox_set(e, FrameCorner, { 1 });
    zox_set(e, OutlineThickness, { 1 });
    zox_set(e, FillColor, { style_fill(world, zox_id(Element)) });
    zox_set(e, OutlineColor, { style_outline(world, zox_id(Element)) });
    return e;
}
