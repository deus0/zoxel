// A 3D button: a frame3 that selects (navigated, or a ray) and clicks, as a 2D button does (elements2/pre/button.c)
//  - Element: the interaction systems (select colours, click events) are for every element, 2D or 3D
entity spawn_prefab_button3(ecs* world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("button3");
    zox_add(e, Element);
    zox_add(e, NavigationElement);
    zox_add(e, Selectable);
    zox_setv(e, SelectState, 0);
    zox_add(e, Clickable);
    zox_add(e, ClickMakeSound);
    zox_setv(e, ClickState, 0);
    zox_setv(e, Clicker, 0);
    zox_setv(e, ClickEvent, NULL);
    zox_setv(e, ClickDisabled, 0);
    zox_setv(e, FrameCorner, default_button_corner);
    zox_setv(e, OutlineThickness, default_button_frame_thickness);
    zox_setv(e, FillColor, style_fill(world, zox_id(Button)));
    zox_setv(e, OutlineColor, style_outline(world, zox_id(Button)));
    zox_setv(e, ElementFillColor, style_fill(world, zox_id(Button)));
    zox_setv(e, ElementOutlineColor, style_outline(world, zox_id(Button)));
    zox_setv(e, SelectedFillColor, style_selected_fill(world, zox_id(Button)));
    zox_setv(e, SelectedOutlineColor, style_selected_outline(world, zox_id(Button)));
    return e;
}
