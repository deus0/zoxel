// a glyph map's look, its key: its cell's pixels (its glyphs' texture size), their FontThickness and OutlineThickness,
//  centred (CentredGlyph) or not
static inline uint glyph_map_look(int cell, byte thickness, byte outline, byte centred) {
    return (uint) cell << 24 | (uint) thickness << 16 | (uint) outline << 8 | (centred ? 1 : 0);
}

// the glyph map of a look, 0 if none: maps are few, one a look, kept (one spawned this frame isn't found until the
//  merge)
entity glyph_map_find(ecs* world, uint look) {
    entity found = 0;
    zox_each_begin(GlyphMap);
        if (!found && glyph_map_look(zox_getv(e, TextureSize).x / glyph_map_columns, zox_getv(e, FontThickness),
            zox_getv(e, OutlineThickness), zox_has(e, CentredGlyph)) == look)
        {
            found = e;
        }
    zox_each_end();
    return found;
}

entity spawn_glyph_map(ecs* world, uint look) {
    zox_instance(prefab_glyph_map);
    zox_name("glyph_map");
    const int cell = look >> 24;
    zox_setv(e, TextureSize, ((int2) { cell * glyph_map_columns, cell * glyph_map_rows }));
    zox_setv(e, FontThickness, (look >> 16) & 255);
    zox_setv(e, OutlineThickness, (look >> 8) & 255);
    if (look & 1) {
        zox_add(e, CentredGlyph);
    }
    return e;
}
