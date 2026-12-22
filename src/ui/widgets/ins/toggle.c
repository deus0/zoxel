// a button that toggles its ActiveState
entity spawn_toggle(ecs* world, entity prefab, entity parent, const char* text, int2 position, int2 size, float2 anchor,
    byte font_size, byte2 padding, color fill, color outline, color font_fill, color font_outline, byte value)
{
    const entity e = spawn_button(world, prefab, parent, text, position, size, anchor, zox_alignment_centre, font_size,
        padding, fill, outline, font_fill, font_outline).x;
    // TODO: Toggle Prefab
    zox_add(e, Toggle);
    zox_setv(e, ActiveState, value);
    zox_add(e, ActiveStateDirty);
    zox_setv(e, ActiveColor, style_active(world, zox_id(Button)));
    return e;
}
