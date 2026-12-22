// A bar: a back, a front filled to its BarLevel (elementbar_system) and a text over both. On a 2D canvas or a 3D one,
//  prefab's twin (Prefab3)
//  - returns the bar, its text and its front
entity3 spawn_bar(
    ecs* world,
    entity prefab,
    entity parent,
    int2 position,
    int2 size,
    float2 anchor,
    byte font_size,
    byte2 text_padding,
    color back_fill,
    color back_outline,
    color front_fill,
    color front_outline,
    color font_fill,
    color font_outline,
    const char* text)
{
    const entity e = spawn_uic(world, prefab, parent, anchor, position, size, size, back_fill, back_outline);
    zox_name("bar");
    const entity front = spawn_uic(world, prefab_element_frame, e, float2_centre, int2_zero, size, size, front_fill,
        front_outline);
    zox_set_unique_name(front, "bar_front");
    zox_add(front, BarFront);
    const entity label = spawn_text(world, prefab_text, e, int2_zero, float2_half, font_size, zox_alignment_centre,
        text_padding, text, font_fill, font_outline);
    zox_set_unique_name(label, "bar_text");
    return (entity3) { e, label, front };
}

entity2 spawn_ui_bar(
    ecs* world,
    entity prefab,
    entity parent,
    int2 position,
    int2 size,
    float2 position_anchor,
    byte font_size,
    byte2 text_padding,
    color back_color,
    color front_color)
{
    const entity3 bar = spawn_bar(world, prefab, parent, position, size, position_anchor, font_size, text_padding,
        back_color, color_black, front_color, color_black, bar_font_fill, bar_font_outline, "");
    return (entity2) { bar.x, bar.y };
}
