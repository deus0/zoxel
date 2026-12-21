entity spawn_close_button(
    ecs *world,
    entity parent,
    byte size,
    byte padding,
    ClickEvent on_click)
{
    const byte alignment = zox_alignment_right;
    const entity kind = zox_id(CloseButton);
    const entity e = spawn_button(world, prefab_close_button, parent, "X", int2_zero, int2_zero, (float2) { 1, 0.5f },
        alignment, size, byte2_single(padding), style_fill(world, kind), style_outline(world, kind),
        style_font(world, kind), style_font_outline(world, kind)).x;
    zox_set_unique_name(e, "close_button");
    link_element_style(world, e, kind);
    zox_setv(e, MeshAlignment, alignment);
    if (on_click.value) {
        zox_setv(e, ClickEvent, on_click.value);
    } else {
        zox_logw("Close button has no event");
    }
    return e;
}
