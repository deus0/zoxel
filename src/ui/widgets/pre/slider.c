// just a panel with a label and a bar
// the bar can be clicked to reposition the handle as well
entity spawn_prefab_slider(
    ecs* world,
    entity prefab)
{
    zox_prefab_child(prefab);
    zox_prefab_name("slider");
    zox_add(e, SliderLabel);
    zox_add(e, FixToLayout);
    zox_add(e, NavigationElement);  // a gamepad selects it, its stick's left and right step it (navigation_slider_system)
    zox_add(e, Selectable);
    zox_setv(e, SelectState, 0);
    zox_setv(e, ElementFillColor, style_fill(world, zox_id(Element)));
    zox_setv(e, ElementOutlineColor, style_outline(world, zox_id(Element)));
    zox_setv(e, SelectedFillColor, style_selected_fill(world, zox_id(Button)));
    zox_setv(e, SelectedOutlineColor, style_selected_outline(world, zox_id(Button)));
    zox_setv(e, FrameCorner, default_button_corner);
    zox_setv(e, OutlineThickness, default_button_frame_thickness);
    zox_setv(e, FillColor, style_fill(world, zox_id(Element)));
    zox_setv(e, OutlineColor, style_outline(world, zox_id(Element)));
    return e;
}
