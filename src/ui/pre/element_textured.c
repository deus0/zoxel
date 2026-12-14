entity spawn_prefab_ui_textured(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("ui_textured");
    set_texture_graph(world, e, texture_graph_frame);
    zox_add(e, TextureMask);     // coloured as drawn (ui.frag): its colour changes draw nothing
    zox_setv(e, FrameCorner, default_button_corner);
    zox_setv(e, OutlineThickness, default_button_frame_thickness);
    zox_setv(e, FillColor, style_fill(world, zox_id(Element)));
    zox_setv(e, OutlineColor, style_outline(world, zox_id(Element)));
    return e;
}
