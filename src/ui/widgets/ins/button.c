entity2 spawn_button(ecs* world, entity prefab, entity parent, const char* text, int2 position, int2 size, float2 position_anchor, byte alignment, byte font_size, byte2 padding, color fill, color outline, color font_fill, color font_outline) {
    int text_length = text != NULL ? strlen(text) : 0;
    if (!size.x || !size.y) {
        size = (int2) {font_size * text_length, font_size };
        size.x += padding.x * 2;
        size.y += padding.y * 2;
    }
    zox_instance(ui_prefab_for(world, prefab, parent));    // its 3D twin under a 3D parent
    zox_name("button");
    zox_set_parent_non_fragment(world, e, parent);
    ui_layer3_set(world, e, parent);
    zox_set(e, LayoutPosition, { position });
    zox_set(e, LayoutSize, { size });
    zox_set(e, Anchor, { position_anchor });
    zox_set(e, FillColor, { fill });
    zox_set(e, ElementFillColor, { fill });
    zox_set(e, OutlineColor, { outline });
    zox_set(e, ElementOutlineColor, { outline });
    // alignment_to_anchor(alignment)
    entity e2 = spawn_text(world, prefab_text, e, int2_zero, float2_centre, font_size, alignment, padding, text, font_fill, font_outline);
    return (entity2) { e, e2 };
}
