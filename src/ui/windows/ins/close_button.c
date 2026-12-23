entity spawn_close_button(
    ecs *world,
    entity parent,
    byte size,
    byte padding,
    ClickEvent on_click)
{
    const byte alignment = zox_alignment_right;
    const entity kind = zox_id(CloseButton);
    const int2 button_size = int2_single(size + padding * 2);
    const entity e = spawn_button(world, prefab_close_button, parent, "", int2_zero, button_size, (float2) { 1, 0.5f },
        alignment, size, byte2_single(padding), style_fill(world, kind), style_outline(world, kind),
        style_font(world, kind), style_font_outline(world, kind)).x;
    zox_set_unique_name(e, "close_button");
    link_element_style(world, e, kind);
    zox_setv(e, MeshAlignment, alignment);
    // the X: the plus texture turned 45 degrees, its colours the button's font style. A right aligned mesh is drawn left of
    //  its position, the X in the middle of that
    const int2 icon_size = int2_single(size);
    const entity icon = spawn_uic(world, prefab_element, e, float2_half, (int2) { -button_size.x / 2, 0 }, icon_size, icon_size,
        style_font(world, kind), style_font_outline(world, kind));
    // above the button's layer where the button has one (a 3D canvas); a 2D canvas draws by spawn order
    if (zox_has(e, Layer)) {
        zox_setv(icon, Layer, zox_getv(e, Layer) + 1);
    }
    zox_setv(icon, Rotation2, 0);
    zox_setv(icon, LocalRotation2, 45 * degrees_to_radians);
    zox_add(icon, NodeGraphLinker);
    zox_link(world, icon, NodeGraphLink, texture_graph_plus);
    zox_setv(icon, OutlineThickness, icon_size.y >= 16 ? 2 : 1);
    zox_add(icon, Generate);
    if (on_click.value) {
        zox_setv(e, ClickEvent, on_click.value);
    } else {
        zox_logw("Close button has no event");
    }
    return e;
}
