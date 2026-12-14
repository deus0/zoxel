entity spawn_prefab_body(
    ecs* world,
    entity prefab)
{
    zox_prefab_child(prefab);
    zox_prefab_name("window_body");
    zox_add(e, WindowBody);
    // Texture
    zox_add(e, FixToLayout);
    set_texture_graph(world, e, texture_graph_frame);
    zox_add(e, TextureMask);     // coloured as drawn (ui.frag): its colour changes draw nothing
    zox_setv(e, FrameCorner, window_corner_size);
    zox_setv(e, OutlineThickness, window_outline_size);
    zox_setv(e, FillColor, style_fill(world, zox_id(Window)));
    zox_setv(e, OutlineColor, style_outline(world, zox_id(Window)));
    // Selection
    zox_add(e, Selectable);
    zox_setv(e, SelectState, 0);
    // Clicking
    zox_add(e, Clickable);
    zox_setv(e, ClickState, 0);
    zox_setv(e, Clicker, 0);
    zox_setv(e, ClickEvent, NULL);
    zox_setv(e, ClickDisabled, 0);
    return e;
}
