zox_tag(FontStyle);
zox_tag(FontFile);
zox_tag(TTFFontStyle);
zox_tag(Font);
zox_tag(GlyphNode);      // a glyph's character drawn on its texture (ins/graph.c, glyph_step)
zox_tag(Glyph);
zox_tag(CentredGlyph);
// a font's glyphs in one texture, a cell each (ins/glyph_map.c): a glyph mapped text's quads take their uvs from it
zox_tag(GlyphMap);
zox_tag(GenerateGlyphMap);   // work: its cells drawn (glyph_map_draw_system), again when the font loads
zoxc_byte(FontThickness);
zoxc_byte(GlyphIndex);
zoxc_ushort(DataIndex);
zoxc_color(FontFillColor);
zoxc_color(FontOutlineColor);
zox_tag(FontLink);
zoxc_arrayd(FontData, byte2);
// States
zoxc_byte(GlyphDirty);

#define zox_zigel_dirty_position 1
#define zox_zigel_dirty_update 2
#define zox_zigel_dirty_end 0

void zox_components_zigels(ecs *world) {
    zoxd_tag(FontFile);
    zoxd_tag(FontStyle);
    zoxd_tag(TTFFontStyle);
    zoxd_tag(Font);
    zoxd_tag(GlyphNode);
    zoxd_tag(Glyph);
    zoxd_tag(CentredGlyph);
    zoxd_tag(GlyphMap);
    zoxd_tag(GenerateGlyphMap);
    zoxd_byte(FontThickness);
    zoxd_byte(GlyphIndex);
    zoxd_ushort(DataIndex);
    zoxd_color(FontFillColor);
    zoxd_color(FontOutlineColor);
    zoxd_arrayd(FontData);
    zoxd_nf_link(FontLink);
    // States
    zoxd_byte(GlyphDirty);
}
