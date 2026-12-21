// a slider, its name on it, and its handle at value within bounds; returns the slider and its handle
entity2 spawn_slider(ecs* world, entity prefab, entity prefab_handle, entity parent, const char* name, int2 position,
    int2 size, float2 anchor, float value, float2 bounds, byte handle_width, color fill, color outline, byte font_size,
    color font_fill, color font_outline)
{
    zox_instance(ui_prefab_for(world, prefab, parent));     // its 3D twin under a 3D parent
    zox_name("slider");
    zox_set(e, SliderLabel, { name });
    zox_set_parent_non_fragment(world, e, parent);
    ui_layer3_set(world, e, parent);
    zox_set(e, LayoutPosition, { position });
    zox_set(e, LayoutSize, { size });
    zox_set(e, Anchor, { anchor });
    zox_set(e, FillColor, { fill });
    zox_set(e, OutlineColor, { outline });
    zox_set(e, ElementFillColor, { fill });
    zox_set(e, ElementOutlineColor, { outline });
    // spawn handle
    const float percent = clampf((value - bounds.x) / (bounds.y - bounds.x), 0, 1);
    const int2 handle_position = { - size.x / 2 + handle_width / 2 + (int) ((size.x - handle_width) * percent), 0 };
    const int2 handle_size = { handle_width, size.y };
    const entity handle = spawn_handle(
        world,
        prefab_handle,
        e,
        size,
        handle_position,
        handle_size,
        float2_half,
        style_fill(world, zox_id(ElementHandle)),
        style_outline(world, zox_id(ElementHandle)),
        0);
    zox_set(handle, SlideBounds, { bounds });
    zox_set_parent_non_fragment(world, handle, e);
    spawn_text(world, prefab_text, e, int2_zero, float2_centre, font_size, zox_alignment_centre, byte2_zero, name,
        font_fill, font_outline);
    return (entity2) { e, handle };
}
