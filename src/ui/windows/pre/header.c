entity spawn_prefab_header(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("header");
    zox_add(e, Header);
    // Texture
    zox_add(e, FixToLayout);
    set_texture_graph(world, e, texture_graph_frame);
    zox_add(e, TextureMask);     // coloured as drawn (ui.frag): its colour changes draw nothing
    zox_setv(e, FrameCorner, header_corner_size);
    zox_setv(e, OutlineThickness, header_outline_size);
    zox_setv(e, FillColor, style_fill(world, zox_id(Header)));
    zox_setv(e, OutlineColor, style_outline(world, zox_id(Header)));
    zox_setv(e, ElementFillColor, style_fill(world, zox_id(Header)));
    zox_setv(e, ElementOutlineColor, style_outline(world, zox_id(Header)));
    // Dragging
    zox_add(e, Dragable);
    zox_setv(e, DraggableState, 0);
    zox_setv(e, DraggingDelta, int2_zero);
    return e;
}
