// a glyph map: a font's glyphs in one texture, a cell each, glyph_map_columns a row (cell i: column i % columns, row
//  i / columns), each cell drawn as a glyph's own texture is (glyph_draw), a mask (fill red, outline green); one a look
//  (ins/glyph_map.c), the texture of the texts using it (texts' TextGlyphMap, their MeshTextureLink)
#define glyph_map_columns 16
#define glyph_map_rows ((fonts_used + glyph_map_columns - 1) / glyph_map_columns)
#define glyph_map_cells (glyph_map_columns * glyph_map_rows)
entity prefab_glyph_map;

entity spawn_prefab_glyph_map(ecs* world) {
    zox_prefab();
    zox_prefab_name("glyph_map");
    zox_add(e, GlyphMap);
    zox_add(e, Texture);
    zox_setv(e, TextureData, 0);
    zox_setv(e, TextureSize, int2_zero);
    zox_setv(e, TextureGPULink, 0);
    zox_setv(e, FontThickness, 1);
    zox_setv(e, OutlineThickness, 0);
    zox_add(e, GenerateGlyphMap);
    zox_add(e, PreInitialize);
    return e;
}
