entity spawn_prefab_scrollbar(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("scrollbar");
    // Select
    zox_add(e, Selectable);
    zox_set(e, SelectState, { 0 });
    // Click
    zox_add(e, Clickable);
    zox_setv(e, ClickState, 0);
    zox_set(e, Clicker, { 0 });
    zox_set(e, ClickEvent, { NULL });
    zox_set(e, ClickDisabled, { 0 });
    zox_set(e, ElementMargins, { int2_zero });
    zox_add(e, FixToLayout);
    set_texture_graph(world, e, texture_graph_frame);
    zox_set(e, FrameCorner, { default_button_corner });
    zox_set(e, OutlineThickness, { default_button_frame_thickness });
    zox_set(e, FillColor, { style_fill(world, zox_id(Button)) });
    zox_set(e, OutlineColor, { style_outline(world, zox_id(Element)) });
    return e;
}
