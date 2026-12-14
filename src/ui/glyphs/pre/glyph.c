entity spawn_prefab_glyph(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("glpyh");
    zox_add(e, Glyph);
    set_texture_graph(world, e, glyph_graph);
    zox_add(e, TextureMask);    // coloured as drawn (ui.frag): a text's colour change draws nothing
    zox_add(e, MaskBackdrop);   // its letters on a dark backdrop (doc/design/ui.md, VR glass)
    zox_setv(e, DataIndex, 0); // Position in TextData of parent
    zox_setv(e, GlyphIndex, 0); // Stores the ASCII byte
    zox_setv(e, Seed, 123);
    zox_setv(e, FillColor, color_white);
    zox_setv(e, OutlineColor, color_white);
    zox_setv(e, FontThickness, 1);
    zox_setv(e, OutlineThickness, 1);
    return e;
}
